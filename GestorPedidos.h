#ifndef GESTORPEDIDOS_H
#define GESTORPEDIDOS_H

#include <string>
#include "Pedido.h"
#include "TablaHash.h"

using namespace std;

// GestorPedidos: dueno de los Pedido (new/delete). Coordina Hash, Heap y Arbol y mantiene las estadisticas O(1).

class GestorPedidos
{
private:
    TablaHash tabla;              // busqueda por id
    int totalPedidos;
    long long montoTotalCentavos;

public:
    GestorPedidos();
    ~GestorPedidos();
    GestorPedidos(const GestorPedidos&) = delete;
    GestorPedidos& operator=(const GestorPedidos&) = delete;

    // Opcion 1. Devuelve false si no se pudo abrir el archivo.
    bool cargarCSV(const string& ruta, int& validos, int& invalidos, int& duplicados, double& ms);

    // Opcion 3. Repite la busqueda 'repeticiones' veces y deja el promedio en microsegundos.
    Pedido* buscarPedido(const string& id, int repeticiones, double& microsPromedio) const;

    // Opcion 9
    int getTotalPedidos() const { return totalPedidos; }
    long long getMontoTotalCentavos() const { return montoTotalCentavos; }

    // Opcion oculta 99: estadisticas de la hash con ambas funciones (para el informe)
    void compararFuncionesHash() const;
};

#endif // GESTORPEDIDOS_H
