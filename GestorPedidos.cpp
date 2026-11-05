#include <iostream>
#include <iomanip>
#include <chrono>
#include "GestorPedidos.h"
#include "Archivos.h"

GestorPedidos::GestorPedidos()
{
    totalPedidos = 0;
    montoTotalCentavos = 0;
}

// Borra cada Pedido recorriendo la hash. Despues, el destructor de 'tabla' libera solo sus nodos.
GestorPedidos::~GestorPedidos()
{
    for (int i = 0; i < tabla.getCapacidad(); i++)
        for (NodoHash* actual = tabla.getBucket(i); actual != nullptr; actual = actual->siguiente)
            delete actual->pedido;
}

bool GestorPedidos::agregar(Pedido* p)
{
    if (!tabla.insertar(p))
        return false;
    arbol.insertar(p);
    totalPedidos++;
    montoTotalCentavos += p->montoCentavos;
    return true;
}

bool GestorPedidos::cargarCSV(const string& ruta, int& validos, int& invalidos, int& duplicados, double& ms)
{
    validos = 0;
    duplicados = 0;
    auto inicio = chrono::steady_clock::now();

    int leidos;
    Pedido** pedidos = leerCSV(ruta, leidos, invalidos);
    if (pedidos == nullptr)
        return false;

    Pedido** pendientes = new Pedido*[leidos > 0 ? leidos : 1]; // los que iran al heap
    int numPendientes = 0;

    for (int i = 0; i < leidos; i++)
    {
        Pedido* p = pedidos[i];
        if (agregar(p))
        {
            validos++;
            if (p->estado == "Pendiente")
                pendientes[numPendientes++] = p;
        }
        else
        {
            duplicados++;
            cout << "  Pedido " << p->idPedido << " rechazado: id duplicado\n";
            delete p; // nadie mas lo guarda
        }
    }
    heap.construirHeapify(pendientes, numPendientes); // Floyd O(N) en vez de N inserciones
    delete[] pendientes;
    delete[] pedidos; // solo los arreglos, los Pedido ya estan en las estructuras

    auto fin = chrono::steady_clock::now();
    ms = chrono::duration<double, milli>(fin - inicio).count();
    return true;
}

Pedido* GestorPedidos::buscarPedido(const string& id, int repeticiones, double& microsPromedio) const
{
    Pedido* encontrado = nullptr;
    auto inicio = chrono::steady_clock::now();
    for (int r = 0; r < repeticiones; r++)
        encontrado = tabla.buscar(id);
    auto fin = chrono::steady_clock::now();
    microsPromedio = chrono::duration<double, micro>(fin - inicio).count() / repeticiones;
    return encontrado;
}

int GestorPedidos::despachar(int n, Pedido** lote, double& micros)
{
    int despachados = 0;
    auto inicio = chrono::steady_clock::now();
    while (despachados < n && !heap.estaVacio())
    {
        Pedido* p = heap.extraerMax(); // sale del heap (indiceHeap = -1), sigue en Hash y Arbol
        p->estado = "EnTransito";
        lote[despachados++] = p;
    }
    auto fin = chrono::steady_clock::now();
    micros = chrono::duration<double, micro>(fin - inicio).count();
    return despachados;
}

int GestorPedidos::primerosPorFecha(int n, Pedido** salida, double& microsPromedio) const
{
    const int REPETICIONES = 1000;
    int copiados = 0;
    auto inicio = chrono::steady_clock::now();
    for (int r = 0; r < REPETICIONES; r++)
        copiados = arbol.primerosN(n, salida);
    auto fin = chrono::steady_clock::now();
    microsPromedio = chrono::duration<double, micro>(fin - inicio).count() / REPETICIONES;
    return copiados;
}

void GestorPedidos::consultarRango(const string& fechaInicio, const string& fechaFin,
                                   int& cantidad, long long& montoCentavos, double& microsPromedio) const
{
    long long desde = convertirFechaHora(fechaInicio, "00:00:00");
    long long hasta = convertirFechaHora(fechaFin, "23:59:59");

    const int REPETICIONES = 100;
    auto inicio = chrono::steady_clock::now();
    for (int r = 0; r < REPETICIONES; r++)
        arbol.consultarRango(desde, hasta, cantidad, montoCentavos);
    auto fin = chrono::steady_clock::now();
    microsPromedio = chrono::duration<double, micro>(fin - inicio).count() / REPETICIONES;
}

// Inserta los pedidos cargados en una tabla temporal con la funcion dada y muestra sus estadisticas.
// Las tablas temporales solo guardan punteros: al destruirse no borran los Pedido.
static void estadisticasCon(const TablaHash& origen, TipoHash tipo, const string& nombre)
{
    TablaHash prueba(101, tipo);
    for (int i = 0; i < origen.getCapacidad(); i++)
        for (NodoHash* n = origen.getBucket(i); n != nullptr; n = n->siguiente)
            prueba.insertar(n->pedido);

    // Tiempo promedio de buscar todos los ids una vez
    auto inicio = chrono::steady_clock::now();
    for (int i = 0; i < origen.getCapacidad(); i++)
        for (NodoHash* n = origen.getBucket(i); n != nullptr; n = n->siguiente)
            prueba.buscar(n->pedido->idPedido);
    auto fin = chrono::steady_clock::now();
    double micros = chrono::duration<double, micro>(fin - inicio).count() / prueba.getCantidad();

    cout << left << setw(16) << nombre << right
         << setw(10) << prueba.getCantidad()
         << setw(11) << prueba.getCapacidad()
         << setw(9) << fixed << setprecision(3) << prueba.factorCarga()
         << setw(12) << prueba.getColisiones()
         << setw(10) << prueba.bucketsUsados()
         << setw(10) << prueba.cadenaMasLarga()
         << setw(14) << setprecision(4) << micros << "\n";
}

void GestorPedidos::mostrarDiagnostico() const
{
    if (totalPedidos == 0)
    {
        cout << "No hay pedidos cargados.\n";
        return;
    }
    cout << left << setw(16) << "Funcion" << right
         << setw(10) << "Cantidad" << setw(11) << "Capacidad" << setw(9) << "Carga"
         << setw(12) << "Colisiones" << setw(10) << "Usados" << setw(10) << "MaxCad"
         << setw(14) << "Busq.(us)" << "\n";
    estadisticasCon(tabla, HASH_SUMA_ASCII, "Suma ASCII");
    estadisticasCon(tabla, HASH_POLINOMIAL, "Polinomial");

    string error;
    if (heap.verificar(error))
        cout << "Heap (" << heap.getTamano() << " pendientes): OK\n";
    else
        cout << "Heap: ERROR -> " << error << "\n";

    // Arbol: propiedades Red-Black y misma cantidad que la hash
    int nodos = arbol.contarNodos();
    cout << "Arbol RB valido: " << (arbol.esValidoRB() ? "SI" : "NO")
         << " | Altura negra: " << arbol.alturaNegra()
         << " | Nodos: " << nodos << " (hash: " << tabla.getCantidad() << ") -> "
         << (nodos == tabla.getCantidad() ? "OK" : "ERROR") << "\n";

    // Rango de prueba: arbol con poda vs recorrido completo de la hash (sin poda)
    long long desde = convertirFechaHora("2026-03-01", "00:00:00");
    long long hasta = convertirFechaHora("2026-03-31", "23:59:59");
    int cantArbol;
    long long montoArbol;
    arbol.consultarRango(desde, hasta, cantArbol, montoArbol);

    int cantTodos = 0;
    long long montoTodos = 0;
    for (int i = 0; i < tabla.getCapacidad(); i++)
        for (NodoHash* n = tabla.getBucket(i); n != nullptr; n = n->siguiente)
            if (n->pedido->fechaHora >= desde && n->pedido->fechaHora <= hasta)
            {
                cantTodos++;
                montoTodos += n->pedido->montoCentavos;
            }
    cout << "Rango 2026-03-01 a 2026-03-31: arbol " << cantArbol << " / $" << centavosTexto(montoArbol)
         << " | recorrido completo " << cantTodos << " / $" << centavosTexto(montoTodos) << " -> "
         << ((cantArbol == cantTodos && montoArbol == montoTodos) ? "OK" : "ERROR") << "\n";
}
