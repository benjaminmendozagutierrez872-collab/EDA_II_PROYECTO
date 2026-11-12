#ifndef TABLAHASH_H
#define TABLAHASH_H

#include <string>
#include "Pedido.h"

using namespace std;

// Tabla hash con encadenamiento, busqueda por idPedido

struct NodoHash
{
    Pedido* pedido;
    NodoHash* siguiente;
    NodoHash(Pedido* p) { pedido = p; siguiente = nullptr; }
};

enum TipoHash { HASH_SUMA_ASCII, HASH_POLINOMIAL };

class TablaHash
{
private:
    NodoHash** tabla;
    int capacidad; // numero de buckets
    int cantidad; // elementos guardados
    int colisiones;
    TipoHash tipo;

    int hashSumaASCII(const string& clave) const;
    int hashPolinomial(const string& clave) const;
    int funcionHash(const string& clave) const;

    static bool esPrimo(int n);
    static int siguientePrimo(int n);
    void rehash();

public:
    TablaHash(int capacidadInicial = 101, TipoHash tipoHash = HASH_POLINOMIAL);
    ~TablaHash();
    TablaHash(const TablaHash&) = delete;
    TablaHash& operator=(const TablaHash&) = delete;

    bool insertar(Pedido* p);
    Pedido* buscar(const string& id) const;
    bool eliminar(const string& id);

    // Estadisticas
    int getCantidad() const { return cantidad; }
    int getCapacidad() const { return capacidad; }
    int getColisiones() const { return colisiones; }
    double factorCarga() const { return (double)cantidad / capacidad; }
    int bucketsUsados() const;
    int cadenaMasLarga() const;

    NodoHash* getBucket(int i) const { return tabla[i]; }
};

#endif // TABLAHASH_H
