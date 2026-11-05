#ifndef GESTORPEDIDOS_H
#define GESTORPEDIDOS_H

#include <string>
#include "Pedido.h"
#include "TablaHash.h"
#include "MaxHeap.h"
#include "ArbolRB.h"

using namespace std;

// GestorPedidos: dueno de los Pedido (new/delete). Coordina Hash, Heap y Arbol y mantiene las estadisticas O(1).

class GestorPedidos
{
private:
    TablaHash tabla;              // busqueda por id
    MaxHeap heap;                 // solo los Pendiente, por prioridad
    ArbolRB arbol;                // todos, por (fechaHora, idPedido)
    int totalPedidos;
    long long montoTotalCentavos;

    // Inserta en Hash y Arbol y actualiza contadores. false si el id ya existe (no toca nada).
    // El heap va aparte: heapify en la carga, insertar en el registro individual.
    bool agregar(Pedido* p);

    // Comprueba Arbol (RB), Heap e igualdad de cantidades y montos entre estructuras y contadores.
    bool estructurasConsistentes(string& error) const;
    void pruebaEstres() const; // parte de la opcion 99

public:
    GestorPedidos();
    ~GestorPedidos();
    GestorPedidos(const GestorPedidos&) = delete;
    GestorPedidos& operator=(const GestorPedidos&) = delete;

    // Opcion 1. Devuelve false si no se pudo abrir el archivo.
    bool cargarCSV(const string& ruta, int& validos, int& invalidos, int& duplicados, double& ms);

    // Opcion 2. 'datos' ya validado. Crea el Pedido (new) y lo inserta en Hash, Arbol y Heap (si es Pendiente).
    // Devuelve false si el id ya existe (no crea nada).
    bool registrar(const Pedido& datos, double& micros);

    // Opcion 3. Repite la busqueda 'repeticiones' veces y deja el promedio en microsegundos.
    Pedido* buscarPedido(const string& id, int repeticiones, double& microsPromedio) const;

    // Opcion 4. Saca hasta n pedidos del heap, los pasa a EnTransito y los deja en 'lote'
    // (arreglo de al menos n posiciones). Devuelve cuantos despacho. 'micros' = tiempo total.
    int despachar(int n, Pedido** lote, double& micros);

    // Opcion 5. Copia en 'salida' los primeros n por fecha. Repite y promedia el tiempo.
    int primerosPorFecha(int n, Pedido** salida, double& microsPromedio) const;

    // Opcion 6. Fechas "AAAA-MM-DD" ya validadas. Rango cerrado: inicio 00:00:00, fin 23:59:59.
    void consultarRango(const string& fechaInicio, const string& fechaFin,
                        int& cantidad, long long& montoCentavos, double& microsPromedio) const;

    // Opcion 7. Transiciones solo hacia adelante (decision 12). "Cancelado" llama a cancelar.
    // Si no se puede, devuelve false y deja el motivo en 'error'.
    bool actualizarEstado(const string& id, const string& nuevoEstado, string& error, double& micros);

    // Opcion 8. Solo Pendiente o EnTransito. Quita de Heap, Arbol y Hash, ajusta contadores y hace delete.
    bool cancelar(const string& id, string& error, double& micros);

    // Para el benchmark (opcion 98): busqueda sin medir y capacidades para estimar memoria
    Pedido* buscar(const string& id) const { return tabla.buscar(id); }
    int getCapacidadHash() const { return tabla.getCapacidad(); }
    int getCapacidadHeap() const { return heap.getCapacidad(); }

    // Opcion 9
    int getPendientes() const { return heap.getTamano(); }
    int getTotalPedidos() const { return totalPedidos; }
    long long getMontoTotalCentavos() const { return montoTotalCentavos; }

    // Opcion oculta 99: hash con ambas funciones + verificacion de Heap y Arbol (para el informe)
    void mostrarDiagnostico() const;
};

#endif // GESTORPEDIDOS_H
