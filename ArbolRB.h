#ifndef ARBOLRB_H
#define ARBOLRB_H

#include "Pedido.h"

// Arbol Red-Black ordenado por fecha y hora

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

    static bool esMenor(const Pedido* a, const Pedido* b);

    NodoRB* minimo(NodoRB* n) const;
    NodoRB* maximo(NodoRB* n) const;
    void rotacionIzquierda(NodoRB* x);
    void rotacionDerecha(NodoRB* x);
    NodoRB* insertarBST(Pedido* p);
    void repararInsercion(NodoRB* k);

    void transplantar(NodoRB* u, NodoRB* v);
    NodoRB* buscarNodo(const Pedido* p) const;
    void eliminarNodoHelper(NodoRB* z);
    void repararEliminacion(NodoRB* x);

    void inordenHelper(NodoRB* n, Pedido** salida, int limite, int& k) const;
    void rangoHelper(NodoRB* n, long long desde, long long hasta, int& cantidad, long long& monto) const;
    int contarHelper(NodoRB* n) const;
    int validarAlturaNegra(NodoRB* n) const;
    bool verificarOrden(NodoRB* n, Pedido*& anterior) const;
    void destruirArbol(NodoRB* n);

public:
    ArbolRB();
    ~ArbolRB();
    ArbolRB(const ArbolRB&) = delete;
    ArbolRB& operator=(const ArbolRB&) = delete;

    void insertar(Pedido* p);
    bool eliminar(const Pedido* p);

    // Primeros n pedidos en orden cronologico
    int primerosN(int n, Pedido** salida) const;

    // Consulta por rango de fechas
    void consultarRango(long long desde, long long hasta, int& cantidad, long long& montoCentavos) const;

    int contarNodos() const;
    int alturaNegra() const;
    bool esValidoRB() const;
};

#endif // ARBOLRB_H
