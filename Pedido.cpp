#include "Pedido.h"
#include <iostream>
#include <iomanip>

// true si todos los caracteres de s[desde .. desde+cant-1] son digitos
static bool sonDigitos(const string& s, int desde, int cant)
{
    for (int i = desde; i < desde + cant; i++)
        if (s[i] < '0' || s[i] > '9')
            return false;
    return true;
}

bool esBisiesto(int anio)
{
    return (anio % 4 == 0 && anio % 100 != 0) || anio % 400 == 0;
}

int diasDelMes(int anio, int mes)
{
    int dias[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (mes == 2 && esBisiesto(anio))
        return 29;
    return dias[mes - 1];
}

bool fechaValida(const string& fecha)
{
    // Formato exacto AAAA-MM-DD
    if (fecha.size() != 10 || fecha[4] != '-' || fecha[7] != '-')
        return false;
    if (!sonDigitos(fecha, 0, 4) || !sonDigitos(fecha, 5, 2) || !sonDigitos(fecha, 8, 2))
        return false;

    int anio = stoi(fecha.substr(0, 4));
    int mes  = stoi(fecha.substr(5, 2));
    int dia  = stoi(fecha.substr(8, 2));
    if (anio < 1 || mes < 1 || mes > 12)
        return false;
    return dia >= 1 && dia <= diasDelMes(anio, mes);
}

bool horaValida(const string& hora)
{
    // Formato exacto hh:mm:ss
    if (hora.size() != 8 || hora[2] != ':' || hora[5] != ':')
        return false;
    if (!sonDigitos(hora, 0, 2) || !sonDigitos(hora, 3, 2) || !sonDigitos(hora, 6, 2))
        return false;

    int h = stoi(hora.substr(0, 2));
    int m = stoi(hora.substr(3, 2));
    int s = stoi(hora.substr(6, 2));
    return h <= 23 && m <= 59 && s <= 59;
}

long long convertirFechaHora(const string& fecha, const string& hora)
{
    long long anio = stoi(fecha.substr(0, 4));
    long long mes  = stoi(fecha.substr(5, 2));
    long long dia  = stoi(fecha.substr(8, 2));
    long long h    = stoi(hora.substr(0, 2));
    long long m    = stoi(hora.substr(3, 2));
    long long s    = stoi(hora.substr(6, 2));
    // Al ordenar este numero se ordena cronologicamente
    return anio * 10000000000LL + mes * 100000000LL + dia * 1000000LL
         + h * 10000LL + m * 100LL + s;
}

string fechaTexto(long long fechaHora)
{
    long long fecha = fechaHora / 1000000;          // AAAAMMDD
    string t = to_string(fecha);                    // "20260601"
    return t.substr(0, 4) + "-" + t.substr(4, 2) + "-" + t.substr(6, 2);
}

string horaTexto(long long fechaHora)
{
    long long hora = fechaHora % 1000000;           // hhmmss
    string t = to_string(hora + 1000000).substr(1); // agrega ceros a la izquierda: "083000"
    return t.substr(0, 2) + ":" + t.substr(2, 2) + ":" + t.substr(4, 2);
}

bool textoACentavos(const string& texto, long long& centavos)
{
    // Acepta "45", "45.5" o "45.50". Se evita double para no perder precision.
    if (texto.empty() || texto.size() > 15)
        return false;

    long long entero = 0, decimales = 0;
    int cantDecimales = 0;
    bool hayPunto = false;
    int digitosEnteros = 0;

    for (char c : texto)
    {
        if (c == '.')
        {
            if (hayPunto) return false; // dos puntos
            hayPunto = true;
        }
        else if (c >= '0' && c <= '9')
        {
            if (!hayPunto)
            {
                entero = entero * 10 + (c - '0');
                digitosEnteros++;
            }
            else
            {
                if (cantDecimales == 2) return false; // mas de 2 decimales
                decimales = decimales * 10 + (c - '0');
                cantDecimales++;
            }
        }
        else
            return false;
    }

    if (digitosEnteros == 0)
        return false;
    if (cantDecimales == 1)
        decimales *= 10; // "45.5" -> 50 centavos

    centavos = entero * 100 + decimales;
    return true;
}

string centavosTexto(long long centavos)
{
    string dec = to_string(centavos % 100 + 100).substr(1); // siempre 2 digitos
    return to_string(centavos / 100) + "." + dec;
}

bool estadoValido(const string& estado)
{
    return estado == "Pendiente" || estado == "EnTransito" || estado == "Entregado";
}

void mostrarPedido(const Pedido& p)
{
    cout << left << setw(11) << p.idPedido
         << setw(10) << p.dniCliente
         << setw(9)  << p.tipoEnvio
         << right << setw(3) << p.nivelPrioridad
         << setw(11) << centavosTexto(p.montoCentavos) << "  "
         << fechaTexto(p.fechaHora) << " " << horaTexto(p.fechaHora) << "  "
         << p.estado << "\n";
}
