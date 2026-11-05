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

public:
    GestorPedidos();
    ~GestorPedidos();
    GestorPedidos(const GestorPedidos&) = delete;
    GestorPedidos& operator=(const GestorPedidos&) = delete;

    // Opcion 1. Devuelve false si no se pudo abrir el archivo.
    bool cargarCSV(const string& ruta, int& validos, int& invalidos, int& duplicados, double& ms);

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

    // Opcion 9
    int getPendientes() const { return heap.getTamano(); }
    int getTotalPedidos() const { return totalPedidos; }
    long long getMontoTotalCentavos() const { return montoTotalCentavos; }

    // Opcion oculta 99: hash con ambas funciones + verificacion de Heap y Arbol (para el informe)
    void mostrarDiagnostico() const;
};

#endif // GESTORPEDIDOS_H
