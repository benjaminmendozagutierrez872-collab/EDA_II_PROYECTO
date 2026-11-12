#ifndef GESTORPEDIDOS_H
#define GESTORPEDIDOS_H

#include <string>
#include "Pedido.h"
#include "TablaHash.h"
#include "MaxHeap.h"
#include "ArbolRB.h"

using namespace std;

// Coordina la tabla hash, el heap y el arbol

class GestorPedidos
{
private:
    TablaHash tabla;
    MaxHeap heap;
    ArbolRB arbol;
    int totalPedidos;
    long long montoTotalCentavos;

    bool agregar(Pedido* p);

    bool estructurasConsistentes(string& error) const;
    void pruebaEstres() const;

public:
    GestorPedidos();
    ~GestorPedidos();
    GestorPedidos(const GestorPedidos&) = delete;
    GestorPedidos& operator=(const GestorPedidos&) = delete;

    // Carga masiva desde archivo
    bool cargarCSV(const string& ruta, int& validos, int& invalidos, int& duplicados, double& ms);

    // Registrar nuevo pedido
    bool registrar(const Pedido& datos, double& micros);

    // Buscar por ID
    Pedido* buscarPedido(const string& id, int repeticiones, double& microsPromedio) const;

    // Despachar lote
    int despachar(int n, Pedido** lote, double& micros);

    // Consulta ordenada por fecha
    int primerosPorFecha(int n, Pedido** salida, double& microsPromedio) const;

    // Consulta por rango de fechas
    void consultarRango(const string& fechaInicio, const string& fechaFin,
                        int& cantidad, long long& montoCentavos, double& microsPromedio) const;

    // Actualizar estado
    bool actualizarEstado(const string& id, const string& nuevoEstado, string& error, double& micros);

    // Cancelar pedido
    bool cancelar(const string& id, string& error, double& micros);

    Pedido* buscar(const string& id) const { return tabla.buscar(id); }
    int getCapacidadHash() const { return tabla.getCapacidad(); }
    int getCapacidadHeap() const { return heap.getCapacidad(); }

    // Estadisticas
    int getPendientes() const { return heap.getTamano(); }
    int getTotalPedidos() const { return totalPedidos; }
    long long getMontoTotalCentavos() const { return montoTotalCentavos; }

    // Verificacion de las estructuras
    void mostrarDiagnostico() const;
};

#endif // GESTORPEDIDOS_H
