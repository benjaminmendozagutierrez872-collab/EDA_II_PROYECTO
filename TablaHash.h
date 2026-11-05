#ifndef TABLAHASH_H
#define TABLAHASH_H

#include <string>
#include "Pedido.h"

using namespace std;

// TablaHash: busqueda por idPedido. Encadenamiento separado (cada bucket = lista enlazada).
// Guarda Pedido*, nunca los libera (eso lo hace GestorPedidos).

struct NodoHash
{
    Pedido* pedido;      // la clave es pedido->idPedido
    NodoHash* siguiente;
    NodoHash(Pedido* p) { pedido = p; siguiente = nullptr; }
};

enum TipoHash { HASH_SUMA_ASCII, HASH_POLINOMIAL };

class TablaHash
{
private:
    NodoHash** tabla;
    int capacidad;   // numero de buckets (siempre primo)
    int cantidad;    // elementos guardados
    int colisiones;  // elementos que comparten bucket con otro (= cantidad - buckets usados)
    TipoHash tipo;

    int hashSumaASCII(const string& clave) const;   // la de clase: suma de codigos ASCII % capacidad
    int hashPolinomial(const string& clave) const;  // la nuestra: h = h*31 + c (mod capacidad)
    int funcionHash(const string& clave) const;     // usa la elegida en 'tipo'

    static bool esPrimo(int n);
    static int siguientePrimo(int n);
    void rehash();                                  // duplica a siguiente primo y reubica los nodos

public:
    TablaHash(int capacidadInicial = 101, TipoHash tipoHash = HASH_POLINOMIAL);
    ~TablaHash();
    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;

    bool insertar(Pedido* p);                  // false si el id ya existe
    Pedido* buscar(const string& id) const;    // nullptr si no existe
    bool eliminar(const string& id);           // quita el nodo, NO borra el Pedido

    // Estadisticas
    int getCantidad() const { return cantidad; }
    int getCapacidad() const { return capacidad; }
    int getColisiones() const { return colisiones; }
    double factorCarga() const { return (double)cantidad / capacidad; }
    int bucketsUsados() const;
    int cadenaMasLarga() const;

    // Para recorrer la tabla desde fuera (ej: el destructor del Gestor)
    NodoHash* getBucket(int i) const { return tabla[i]; }
};

#endif // TABLAHASH_H
