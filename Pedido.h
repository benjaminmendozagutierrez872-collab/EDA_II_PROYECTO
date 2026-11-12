#ifndef PEDIDO_H
#define PEDIDO_H

#include <string>

using namespace std;

// Datos de un pedido
struct Pedido
{
    string idPedido;
    string dniCliente;
    string tipoEnvio; // Normal, Express, SameDay
    int nivelPrioridad; // 1 a 10
    long long montoCentavos; // monto en centavos
    long long fechaHora; // formato AAAAMMDDhhmmss
    string estado; // Pendiente, EnTransito, Entregado
    int indiceHeap; // posicion en el heap, -1 si no esta

    Pedido() : nivelPrioridad(0), montoCentavos(0), fechaHora(0), indiceHeap(-1) {}
};

// Fecha y hora
bool esBisiesto(int anio);
int diasDelMes(int anio, int mes);
bool fechaValida(const string& fecha);
bool horaValida(const string& hora);
long long convertirFechaHora(const string& fecha, const string& hora);
string fechaTexto(long long fechaHora);
string horaTexto(long long fechaHora);

// Monto
bool textoACentavos(const string& texto, long long& centavos);
string centavosTexto(long long centavos);

// Otros
bool estadoValido(const string& estado); // Pendiente, EnTransito, Entregado
void mostrarPedido(const Pedido& p);

#endif // PEDIDO_H
