#include "Archivos.h"
#include "Pedido.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>

// Numero entero aleatorio en [a, b]
static int aleatorio(mt19937& gen, int a, int b)
{
    uniform_int_distribution<int> dist(a, b);
    return dist(gen);
}

// 5 -> "05"
static string dosDigitos(int n)
{
    return to_string(n + 100).substr(1);
}

bool generarCSV(const string& ruta, int cantidad, unsigned int semilla)
{
    ofstream archivo(ruta);
    if (!archivo.is_open())
        return false;

    mt19937 gen(semilla); // semilla fija: mismos datos en cada ejecucion
    archivo << "idPedido,dniCliente,tipoEnvio,nivelPrioridad,montoDolares,fecha,hora,estado\n";

    for (int i = 1; i <= cantidad; i++)
    {
        // id secuencial: PD-000001, PD-000002, ...
        ostringstream id;
        id << "PD-" << setw(6) << setfill('0') << i;

        // dni de 8 digitos
        int dni = aleatorio(gen, 10000000, 99999999);

        // tipo y prioridad coherentes: Normal 1-3, Express 4-7, SameDay 8-10
        string tipo;
        int prioridad;
        int t = aleatorio(gen, 0, 2);
        if (t == 0)      { tipo = "Normal";  prioridad = aleatorio(gen, 1, 3); }
        else if (t == 1) { tipo = "Express"; prioridad = aleatorio(gen, 4, 7); }
        else             { tipo = "SameDay"; prioridad = aleatorio(gen, 8, 10); }

        // monto entre 5.00 y 999.99 dolares (en centavos)
        long long monto = aleatorio(gen, 500, 99999);

        // fecha valida en 2026 y hora cualquiera
        int mes = aleatorio(gen, 1, 12);
        int dia = aleatorio(gen, 1, diasDelMes(2026, mes));
        string fecha = "2026-" + dosDigitos(mes) + "-" + dosDigitos(dia);
        string hora = dosDigitos(aleatorio(gen, 0, 23)) + ":" + dosDigitos(aleatorio(gen, 0, 59))
                    + ":" + dosDigitos(aleatorio(gen, 0, 59));

        // estado: 70% Pendiente, 20% EnTransito, 10% Entregado (nunca Cancelado)
        int e = aleatorio(gen, 1, 100);
        string estado = (e <= 70) ? "Pendiente" : (e <= 90) ? "EnTransito" : "Entregado";

        archivo << id.str() << "," << dni << "," << tipo << "," << prioridad << ","
                << centavosTexto(monto) << "," << fecha << "," << hora << "," << estado << "\n";
    }
    return true;
}
