#ifndef PEDIDO_H
#define PEDIDO_H

#include <string>

using namespace std;

// Pedido: datos de un pedido. Hay UN solo objeto por pedido (lo crea GestorPedidos con new).
// Las estructuras guardan Pedido* y nunca lo liberan.
struct Pedido
{
    string idPedido;          // "PD-000001"
    string dniCliente;        // 8 digitos
    string tipoEnvio;         // Normal, Express, SameDay
    int nivelPrioridad;       // 1..10
    long long montoCentavos;  // 45.50 dolares -> 4550
    long long fechaHora;      // AAAAMMDDhhmmss, ej: 20260601083000
    string estado;            // Pendiente, EnTransito, Entregado
    int indiceHeap;           // posicion en el Heap, -1 si no esta

    Pedido() : nivelPrioridad(0), montoCentavos(0), fechaHora(0), indiceHeap(-1) {}
};

// Fecha y hora
bool esBisiesto(int anio);
int diasDelMes(int anio, int mes);
bool fechaValida(const string& fecha);   // "AAAA-MM-DD"
bool horaValida(const string& hora);     // "hh:mm:ss"
long long convertirFechaHora(const string& fecha, const string& hora); // usar solo si ambas son validas
string fechaTexto(long long fechaHora);  // 20260601083000 -> "2026-06-01"
string horaTexto(long long fechaHora);   // 20260601083000 -> "08:30:00"

// Monto
bool textoACentavos(const string& texto, long long& centavos); // "45.50" -> 4550 (false si es invalido)
string centavosTexto(long long centavos);                      // 4550 -> "45.50"

// Otros
bool estadoValido(const string& estado); // solo Pendiente, EnTransito, Entregado
void mostrarPedido(const Pedido& p);

#endif // PEDIDO_H
