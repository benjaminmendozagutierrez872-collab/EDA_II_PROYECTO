#ifndef ARBOLRB_H
#define ARBOLRB_H

#include "Pedido.h"

// ArbolRB: arbol Red-Black ordenado por (fechaHora, idPedido). In-order y consulta por rango con poda.
// Basado en el codigo de clase. Usa el centinela TNULL (negro) en lugar de nullptr para las hojas.
// Guarda Pedido*, nunca los libera.

enum Color { ROJO, NEGRO };

struct NodoRB
{
    Pedido* pedido;
    Color color;
    NodoRB *izq, *der, *padre;
    NodoRB(Pedido* p) : pedido(p), color(ROJO), izq(nullptr), der(nullptr), padre(nullptr) {}
};

class ArbolRB
{
private:
    NodoRB* raiz;
    NodoRB* TNULL;

    static bool esMenor(const Pedido* a, const Pedido* b); // clave (fechaHora, idPedido)

    NodoRB* minimo(NodoRB* n) const;
    NodoRB* maximo(NodoRB* n) const;
    void rotacionIzquierda(NodoRB* x);
    void rotacionDerecha(NodoRB* x);
    NodoRB* insertarBST(Pedido* p);
    void repararInsercion(NodoRB* k);

    void transplantar(NodoRB* u, NodoRB* v);   // pone v en el lugar de u
    NodoRB* buscarNodo(const Pedido* p) const;  // por la clave exacta, TNULL si no esta
    void eliminarNodoHelper(NodoRB* z);
    void repararEliminacion(NodoRB* x);

    void inordenHelper(NodoRB* n, Pedido** salida, int limite, int& k) const;
    void rangoHelper(NodoRB* n, long long desde, long long hasta, int& cantidad, long long& monto) const;
    int contarHelper(NodoRB* n) const;
    int validarAlturaNegra(NodoRB* n) const;               // altura negra, o -1 si hay error
    bool verificarOrden(NodoRB* n, Pedido*& anterior) const;
    void destruirArbol(NodoRB* n);

public:
    ArbolRB();
    ~ArbolRB();
    ArbolRB(const ArbolRB&) = delete;
    ArbolRB& operator=(const ArbolRB&) = delete;

    void insertar(Pedido* p);                                // O(log n)
    bool eliminar(const Pedido* p);                          // O(log n). Borra el nodo, NO el Pedido

    // Copia en 'salida' los primeros n pedidos en orden cronologico. Devuelve cuantos copio. O(log n + n)
    int primerosN(int n, Pedido** salida) const;

    // Rango cerrado [desde, hasta] (AAAAMMDDhhmmss). Devuelve cantidad y suma en centavos. O(log n + k)
    void consultarRango(long long desde, long long hasta, int& cantidad, long long& montoCentavos) const;

    int contarNodos() const;
    int alturaNegra() const;                                 // -1 si el arbol no es valido
    bool esValidoRB() const;
};

#endif // ARBOLRB_H
