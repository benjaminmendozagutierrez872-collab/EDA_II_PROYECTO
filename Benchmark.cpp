#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include "Benchmark.h"
#include "GestorPedidos.h"
#include "Archivos.h"

using namespace std;

// Benchmark (opcion 98). Reglas de la decision 16: steady_clock, sin imprimir pedidos dentro de la
// medicion, operaciones muy rapidas repetidas y promediadas. Cada medicion se repite REPETICIONES veces
// sobre un Gestor recien cargado y se reporta el promedio.

typedef chrono::steady_clock Reloj;
const int REPETICIONES = 5;
const string ARCHIVO_MASIVO = "datos/pedidos_masivo.csv";
const string ARCHIVO_TEMPORAL = "datos/tmp_volumen.csv"; // esta en .gitignore

static double msDesde(Reloj::time_point inicio)
{
    return chrono::duration<double, milli>(Reloj::now() - inicio).count();
}

// 7 -> "PD-000007" (mismo formato que el generador)
static string idDe(int i)
{
    ostringstream s;
    s << "PD-" << setw(6) << setfill('0') << i;
    return s.str();
}

// Pedido nuevo (Pendiente) para medir la insercion individual. k = 0..99, ids que no existen en el CSV.
static Pedido pedidoNuevo(int k)
{
    Pedido p;
    p.idPedido = idDe(900000 + k);
    p.dniCliente = "12345678";
    p.nivelPrioridad = 1 + k % 10;
    p.tipoEnvio = (p.nivelPrioridad <= 3) ? "Normal" : (p.nivelPrioridad <= 7) ? "Express" : "SameDay";
    p.montoCentavos = 1000 + k;
    p.fechaHora = 20260615100000LL + (k / 60) * 100 + (k % 60); // 2026-06-15 10:mm:ss
    p.estado = "Pendiente";
    return p;
}

// Carga un Gestor nuevo y devuelve el tiempo de carga en ms (-1 si no se pudo abrir el archivo).
static double cargar(GestorPedidos*& g, const string& ruta)
{
    g = new GestorPedidos();
    int validos, invalidos, duplicados;
    double ms;
    auto inicio = Reloj::now();
    bool ok = g->cargarCSV(ruta, validos, invalidos, duplicados, ms);
    double total = msDesde(inicio);
    return ok ? total : -1;
}

// ===================== 1. TABLA DE OPERACIONES =====================

static bool tablaOperaciones(ostringstream& out)
{
    const int NUM = 11;
    const char* nombre[NUM] = {
        "Carga masiva (10000 pedidos)",
        "Busqueda por ID: primero (PD-000001)",
        "Busqueda por ID: ultimo (PD-010000)",
        "Busqueda por ID: inexistente (PD-999999)",
        "Insercion individual (prom. de 100)",
        "Despacho de 100 urgentes",
        "Consulta ordenada (primeros 30)",
        "Rango: 1 semana (2026-03-02 a 2026-03-08)",
        "Rango: 1 mes (2026-03-01 a 2026-03-31)",
        "Actualizacion de 10 pedidos (Pend->EnTransito)",
        "Eliminacion de 10 pedidos (cancelar)" };
    double suma[NUM] = {0};
    int kSemana = 0, kMes = 0;

    for (int r = 0; r < REPETICIONES; r++)
    {
        GestorPedidos* g;
        double ms = cargar(g, ARCHIVO_MASIVO);
        if (ms < 0)
        {
            delete g;
            return false;
        }
        suma[0] += ms;
        int n = g->getTotalPedidos();
        double us;

        // Busquedas: cada una se repite 100000 veces y se promedia
        g->buscarPedido(idDe(1), 100000, us);       suma[1] += us / 1000;
        g->buscarPedido(idDe(n), 100000, us);       suma[2] += us / 1000;
        g->buscarPedido("PD-999999", 100000, us);   suma[3] += us / 1000;

        // Consultas de solo lectura (ya repiten y promedian por dentro)
        Pedido* primeros[30];
        g->primerosPorFecha(30, primeros, us);      suma[6] += us / 1000;
        long long monto;
        g->consultarRango("2026-03-02", "2026-03-08", kSemana, monto, us);  suma[7] += us / 1000;
        g->consultarRango("2026-03-01", "2026-03-31", kMes, monto, us);     suma[8] += us / 1000;

        // Insercion individual: promedio de 100 registros
        double totalIns = 0;
        for (int k = 0; k < 100; k++)
        {
            g->registrar(pedidoNuevo(k), us);
            totalIns += us;
        }
        suma[4] += totalIns / 100 / 1000;

        // Despacho de 100 (una sola llamada: es destructiva)
        Pedido* lote[100];
        g->despachar(100, lote, us);                suma[5] += us / 1000;

        // Elegir (fuera de la medicion) 10 Pendiente para actualizar y 10 cancelables
        string aActualizar[10], aCancelar[10];
        int na = 0, nc = 0;
        for (int i = 1; i <= n && na < 10; i++)
        {
            Pedido* p = g->buscar(idDe(i));
            if (p != nullptr && p->estado == "Pendiente")
                aActualizar[na++] = p->idPedido;
        }
        for (int i = n / 2; i <= n && nc < 10; i++)
        {
            Pedido* p = g->buscar(idDe(i));
            if (p != nullptr && p->estado != "Entregado")
                aCancelar[nc++] = p->idPedido;
        }
        string error;
        double totalAct = 0, totalCan = 0;
        for (int i = 0; i < na; i++)
        {
            g->actualizarEstado(aActualizar[i], "EnTransito", error, us);
            totalAct += us;
        }
        for (int i = 0; i < nc; i++)
        {
            g->cancelar(aCancelar[i], error, us);
            totalCan += us;
        }
        suma[9] += totalAct / 1000;
        suma[10] += totalCan / 1000;

        delete g; // la destruccion no se mide
    }

    out << "### Operaciones (pedidos_masivo.csv, promedio de " << REPETICIONES << " ejecuciones)\n\n";
    out << "| Operacion | Tiempo (ms) | Tiempo (us) |\n|---|---:|---:|\n";
    for (int i = 0; i < NUM; i++)
    {
        double ms = suma[i] / REPETICIONES;
        out << "| " << nombre[i] << " | " << fixed << setprecision(4) << ms
            << " | " << setprecision(3) << ms * 1000 << " |\n";
    }
    out << "\nPedidos en el rango: semana k = " << kSemana << ", mes k = " << kMes << ".\n"
        << "Busquedas: promedio de 100000 repeticiones; primeros 30: de 1000; rango: de 100.\n\n";
    return true;
}

// ===================== 2. EFECTO DEL VOLUMEN =====================

static bool tablaVolumen(ostringstream& out)
{
    const int NUM = 4;
    int tamanos[NUM] = { 1000, 10000, 100000, 1000000 };
    const int BUSQUEDAS = 10000;

    out << "### Efecto del volumen (archivos generados, promedio de " << REPETICIONES << " ejecuciones)\n\n";
    out << "| N | Carga (ms) | Busqueda (us) | Despacho 100 (ms) | Rango 1 mes (ms) | k del mes |\n"
        << "|---:|---:|---:|---:|---:|---:|\n";

    for (int t = 0; t < NUM; t++)
    {
        int n = tamanos[t];
        cout << "  Generando y midiendo N = " << n << "...\n";
        if (!generarCSV(ARCHIVO_TEMPORAL, n, 2026))
            return false;

        // Ids a buscar: 10000 distintos repartidos por todo el archivo (no siempre el mismo)
        string* ids = new string[BUSQUEDAS];
        for (int j = 0; j < BUSQUEDAS; j++)
            ids[j] = idDe(1 + (int)((long long)j * 7919 % n));

        double sCarga = 0, sBusq = 0, sDesp = 0, sRango = 0;
        int k = 0;
        for (int r = 0; r < REPETICIONES; r++)
        {
            GestorPedidos* g;
            double ms = cargar(g, ARCHIVO_TEMPORAL);
            if (ms < 0)
            {
                delete g;
                delete[] ids;
                return false;
            }
            sCarga += ms;

            int encontrados = 0;
            auto inicio = Reloj::now();
            for (int j = 0; j < BUSQUEDAS; j++)
                if (g->buscar(ids[j]) != nullptr)
                    encontrados++;
            sBusq += msDesde(inicio) * 1000 / BUSQUEDAS;
            if (encontrados != BUSQUEDAS)
                cout << "  Aviso: solo se encontraron " << encontrados << " ids\n";

            double us;
            long long monto;
            g->consultarRango("2026-03-01", "2026-03-31", k, monto, us);
            sRango += us / 1000;

            Pedido* lote[100];
            g->despachar(100, lote, us);
            sDesp += us / 1000;

            delete g;
        }
        delete[] ids;

        out << "| " << n << " | " << fixed << setprecision(4) << sCarga / REPETICIONES
            << " | " << setprecision(4) << sBusq / REPETICIONES
            << " | " << sDesp / REPETICIONES
            << " | " << sRango / REPETICIONES << " | " << k << " |\n";
    }
    ofstream vaciar(ARCHIVO_TEMPORAL); // deja el temporal vacio (puede pesar ~60 MB)
    out << "\nBusqueda = promedio de buscar 10000 ids distintos repartidos por el archivo.\n\n";
    return true;
}

// ===================== 3. MEMORIA ESTIMADA =====================

static void tablaMemoria(ostringstream& out)
{
    GestorPedidos* g;
    if (cargar(g, ARCHIVO_MASIVO) < 0)
    {
        delete g;
        return;
    }
    long long n = g->getTotalPedidos();
    long long capHash = g->getCapacidadHash();
    long long capHeap = g->getCapacidadHeap();
    long long pendientes = g->getPendientes();
    delete g;

    long long bPedidos = n * (long long)sizeof(Pedido);
    long long bNodosHash = n * (long long)sizeof(NodoHash);
    long long bBuckets = capHash * (long long)sizeof(NodoHash*);
    long long bNodosRB = (n + 1) * (long long)sizeof(NodoRB); // + centinela TNULL
    long long bHeap = capHeap * (long long)sizeof(Pedido*);
    long long total = bPedidos + bNodosHash + bBuckets + bNodosRB + bHeap;

    out << "### Memoria estimada con sizeof (" << n << " pedidos)\n\n";
    out << "| Elemento | Bytes c/u | Cantidad | Total (bytes) |\n|---|---:|---:|---:|\n";
    out << "| Pedido | " << sizeof(Pedido) << " | " << n << " | " << bPedidos << " |\n";
    out << "| NodoHash | " << sizeof(NodoHash) << " | " << n << " | " << bNodosHash << " |\n";
    out << "| Celda del arreglo de buckets (NodoHash*) | " << sizeof(NodoHash*) << " | " << capHash << " | " << bBuckets << " |\n";
    out << "| NodoRB (incluye TNULL) | " << sizeof(NodoRB) << " | " << n + 1 << " | " << bNodosRB << " |\n";
    out << "| Celda del heap (Pedido*) | " << sizeof(Pedido*) << " | " << capHeap << " (capacidad; "
        << pendientes << " usadas) | " << bHeap << " |\n";
    out << "| **Total** | | | **" << total << " (~" << fixed << setprecision(2)
        << total / (1024.0 * 1024.0) << " MB)** |\n\n";
    out << "Cada Pedido guarda 4 string (" << sizeof(string) << " bytes c/u). Los textos son cortos (<= 15 caracteres),"
        << " asi que caben dentro del string (optimizacion SSO) y no piden memoria extra."
        << " No se cuenta el overhead interno de cada new (~16 bytes por bloque).\n\n";
}

// ===================== PRINCIPAL =====================

void ejecutarBenchmark()
{
    ostringstream out;
#ifdef __OPTIMIZE__
    out << "\n## Etapa 7: Benchmark (opcion 98) - compilado con optimizacion (Release -O2)\n\n";
#else
    out << "\n## Etapa 7: Benchmark (opcion 98) - compilado SIN optimizacion (Debug): no usar en el informe\n\n";
#endif

    cout << "Midiendo operaciones (" << REPETICIONES << " repeticiones)...\n";
    if (!tablaOperaciones(out))
    {
        cout << "Error: no se pudo abrir " << ARCHIVO_MASIVO << " (genere los archivos con la opcion 10)\n";
        return;
    }
    cout << "Midiendo efecto del volumen (puede tardar ~1 minuto)...\n";
    if (!tablaVolumen(out))
    {
        cout << "Error: no se pudo crear " << ARCHIVO_TEMPORAL << "\n";
        return;
    }
    tablaMemoria(out);

    cout << out.str();
    ofstream archivo("informe/resultados.md", ios::app); // agrega al final, no borra lo anterior
    if (archivo.is_open())
    {
        archivo << out.str();
        cout << "Resultados agregados a informe/resultados.md\n";
    }
    else
        cout << "Aviso: no se pudo abrir informe/resultados.md\n";
}
