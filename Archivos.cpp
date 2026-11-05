#include "Archivos.h"
#include "Pedido.h"
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>

#include <iostream>

// ===================== LECTURA DEL CSV =====================

// true si s no esta vacio y solo tiene digitos
static bool esNumero(const string& s)
{
    if (s.empty())
        return false;
    for (char c : s)
        if (c < '0' || c > '9')
            return false;
    return true;
}

bool parsearLinea(const string& linea, Pedido& p, string& motivo)
{
    // 1. Separar por comas en exactamente 8 campos
    const int NUM_CAMPOS = 8;
    string campo[NUM_CAMPOS];
    int n = 0;
    for (char c : linea)
    {
        if (c == ',')
        {
            n++;
            if (n >= NUM_CAMPOS) { motivo = "mas de 8 campos"; return false; }
        }
        else
            campo[n] += c;
    }
    if (n != NUM_CAMPOS - 1) { motivo = "faltan campos (se esperan 8)"; return false; }
    for (int i = 0; i < NUM_CAMPOS; i++)
        if (campo[i].empty()) { motivo = "campo " + to_string(i + 1) + " vacio"; return false; }

    // 2. Validar cada campo
    const string& id = campo[0];
    // Al menos 6 digitos: PD-000001 ... PD-999999, y PD-1000000 en la prueba de volumen
    if (id.size() < 9 || id.substr(0, 3) != "PD-" || !esNumero(id.substr(3)))
        { motivo = "id invalido (formato PD-xxxxxx): " + id; return false; }

    if (campo[1].size() != 8 || !esNumero(campo[1]))
        { motivo = "dni invalido (8 digitos): " + campo[1]; return false; }

    if (campo[2] != "Normal" && campo[2] != "Express" && campo[2] != "SameDay")
        { motivo = "tipo de envio invalido: " + campo[2]; return false; }

    if (campo[3].size() > 2 || !esNumero(campo[3]) || stoi(campo[3]) < 1 || stoi(campo[3]) > 10)
        { motivo = "prioridad fuera de 1-10: " + campo[3]; return false; }

    long long centavos;
    if (!textoACentavos(campo[4], centavos)) // rechaza negativos, letras y mas de 2 decimales
        { motivo = "monto invalido: " + campo[4]; return false; }

    if (!fechaValida(campo[5]))
        { motivo = "fecha invalida: " + campo[5]; return false; }

    if (!horaValida(campo[6]))
        { motivo = "hora invalida: " + campo[6]; return false; }

    if (campo[7] == "Cancelado")
        { motivo = "estado Cancelado no se carga"; return false; }
    if (!estadoValido(campo[7]))
        { motivo = "estado desconocido: " + campo[7]; return false; }

    // 3. Todo valido: llenar el pedido
    p.idPedido = id;
    p.dniCliente = campo[1];
    p.tipoEnvio = campo[2];
    p.nivelPrioridad = stoi(campo[3]);
    p.montoCentavos = centavos;
    p.fechaHora = convertirFechaHora(campo[5], campo[6]);
    p.estado = campo[7];
    p.indiceHeap = -1;
    return true;
}

Pedido** leerCSV(const string& ruta, int& cantidad, int& invalidos)
{
    cantidad = 0;
    invalidos = 0;
    ifstream archivo(ruta);
    if (!archivo.is_open())
        return nullptr;

    int capacidad = 16;
    Pedido** pedidos = new Pedido*[capacidad];

    string linea;
    int numLinea = 0;
    while (getline(archivo, linea))
    {
        numLinea++;
        if (!linea.empty() && linea.back() == '\r') // archivos con fin de linea de Windows
            linea.pop_back();
        if (numLinea == 1 || linea.empty())         // cabecera o linea en blanco
            continue;

        Pedido temp;
        string motivo;
        if (!parsearLinea(linea, temp, motivo))
        {
            invalidos++;
            cout << "  Linea " << numLinea << " invalida: " << motivo << "\n";
            continue;
        }

        // Arreglo lleno: duplicar capacidad
        if (cantidad == capacidad)
        {
            capacidad *= 2;
            Pedido** nuevo = new Pedido*[capacidad];
            for (int i = 0; i < cantidad; i++)
                nuevo[i] = pedidos[i];
            delete[] pedidos;
            pedidos = nuevo;
        }
        pedidos[cantidad++] = new Pedido(temp);
    }
    return pedidos;
}

// ===================== GENERADOR DE CSV =====================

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
