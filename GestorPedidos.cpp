#include <iostream>
#include <iomanip>
#include <chrono>
#include <random>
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

bool GestorPedidos::registrar(const Pedido& datos, double& micros)
{
    auto inicio = chrono::steady_clock::now();
    if (tabla.buscar(datos.idPedido) != nullptr) // duplicado: no se crea nada
    {
        micros = chrono::duration<double, micro>(chrono::steady_clock::now() - inicio).count();
        return false;
    }
    Pedido* p = new Pedido(datos);
    p->indiceHeap = -1;
    agregar(p);                   // Hash + Arbol + contadores
    if (p->estado == "Pendiente")
        heap.insertar(p);         // O(log n), asigna indiceHeap
    micros = chrono::duration<double, micro>(chrono::steady_clock::now() - inicio).count();
    return true;
}

bool GestorPedidos::actualizarEstado(const string& id, const string& nuevoEstado, string& error, double& micros)
{
    if (nuevoEstado == "Cancelado")
        return cancelar(id, error, micros);

    auto inicio = chrono::steady_clock::now();
    bool ok = false;
    Pedido* p = tabla.buscar(id);
    if (p == nullptr)
        error = "Pedido no encontrado";
    else if (!estadoValido(nuevoEstado))
        error = "estado desconocido (use EnTransito, Entregado o Cancelado)";
    else if (nuevoEstado == p->estado)
        error = "el pedido ya esta en estado " + p->estado;
    else if (nuevoEstado == "Pendiente")
        error = "un pedido no puede volver a Pendiente";
    else if (p->estado == "Entregado")
        error = "el pedido ya fue entregado";
    else if (p->estado == "Pendiente" && nuevoEstado == "Entregado")
        error = "primero debe pasar a EnTransito";
    else
    {
        if (p->estado == "Pendiente")           // Pendiente -> EnTransito: sale del heap
            heap.eliminarEnIndice(p->indiceHeap);
        p->estado = nuevoEstado;                // (EnTransito -> Entregado: solo cambia el estado)
        ok = true;
    }
    micros = chrono::duration<double, micro>(chrono::steady_clock::now() - inicio).count();
    return ok;
}

// Orden de la decision 4: heap, arbol, hash, contadores y al final delete
// (las estructuras todavia leen campos del pedido mientras lo quitan).
bool GestorPedidos::cancelar(const string& id, string& error, double& micros)
{
    auto inicio = chrono::steady_clock::now();
    bool ok = false;
    Pedido* p = tabla.buscar(id);
    if (p == nullptr)
        error = "Pedido no encontrado";
    else if (p->estado == "Entregado")
        error = "un pedido Entregado no se puede cancelar";
    else
    {
        if (p->indiceHeap != -1)
            heap.eliminarEnIndice(p->indiceHeap);
        arbol.eliminar(p);
        tabla.eliminar(p->idPedido);
        totalPedidos--;
        montoTotalCentavos -= p->montoCentavos;
        delete p;
        ok = true;
    }
    micros = chrono::duration<double, micro>(chrono::steady_clock::now() - inicio).count();
    return ok;
}

bool GestorPedidos::estructurasConsistentes(string& error) const
{
    if (!arbol.esValidoRB())
    {
        error = "el arbol no cumple las reglas Red-Black";
        return false;
    }
    if (!heap.verificar(error))
        return false;

    // Recorrer la hash: contar pedidos, pendientes y monto
    int enHash = 0, pendientes = 0;
    long long monto = 0;
    for (int i = 0; i < tabla.getCapacidad(); i++)
        for (NodoHash* n = tabla.getBucket(i); n != nullptr; n = n->siguiente)
        {
            enHash++;
            monto += n->pedido->montoCentavos;
            if (n->pedido->estado == "Pendiente")
                pendientes++;
        }
    if (enHash != tabla.getCantidad() || enHash != arbol.contarNodos() || enHash != totalPedidos)
        error = "cantidades distintas: hash " + to_string(enHash) + ", arbol " + to_string(arbol.contarNodos())
              + ", total " + to_string(totalPedidos);
    else if (pendientes != heap.getTamano())
        error = "pendientes en hash (" + to_string(pendientes) + ") != tamano del heap (" + to_string(heap.getTamano()) + ")";
    else if (monto != montoTotalCentavos)
        error = "el monto total no coincide con la suma de los pedidos";
    else
        return true;
    return false;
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

    pruebaEstres();
}

// Copia todos los pedidos a un Gestor de prueba (registro uno por uno), cancela hasta 1000 al azar
// y verifica las estructuras cada 100 cancelaciones. El Gestor real no se toca.
void GestorPedidos::pruebaEstres() const
{
    GestorPedidos prueba;
    string* ids = new string[totalPedidos];
    int n = 0;
    double micros, sumaRegistro = 0;
    for (int i = 0; i < tabla.getCapacidad(); i++)
        for (NodoHash* nodo = tabla.getBucket(i); nodo != nullptr; nodo = nodo->siguiente)
        {
            prueba.registrar(*nodo->pedido, micros); // copia del pedido
            sumaRegistro += micros;
            ids[n++] = nodo->pedido->idPedido;
        }

    // Mezclar los ids (Fisher-Yates, semilla fija)
    mt19937 gen(2026);
    for (int i = n - 1; i > 0; i--)
    {
        int j = uniform_int_distribution<int>(0, i)(gen);
        string temp = ids[i];
        ids[i] = ids[j];
        ids[j] = temp;
    }

    int cancelados = 0, rechazados = 0, verificaciones = 0;
    double sumaCancelar = 0;
    string error;
    bool ok = prueba.estructurasConsistentes(error);
    for (int i = 0; i < n && cancelados < 1000 && ok; i++)
    {
        string motivo;
        if (!prueba.cancelar(ids[i], motivo, micros))
        {
            rechazados++; // Entregado: no se puede cancelar
            continue;
        }
        cancelados++;
        sumaCancelar += micros;
        if (cancelados % 100 == 0)
        {
            verificaciones++;
            ok = prueba.estructurasConsistentes(error);
        }
    }
    delete[] ids;

    cout << "Prueba de estres (copia): " << cancelados << " cancelados, " << rechazados
         << " rechazados (Entregado), " << verificaciones << " verificaciones -> "
         << (ok ? "OK" : "ERROR: " + error) << "\n";
    if (n > 0 && cancelados > 0)
        cout << "  Registro promedio: " << fixed << setprecision(3) << sumaRegistro / n
             << " us | Cancelacion promedio: " << sumaCancelar / cancelados << " us\n";
}
