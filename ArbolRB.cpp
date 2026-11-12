#include "ArbolRB.h"

ArbolRB::ArbolRB()
{
    TNULL = new NodoRB(nullptr); // centinela
    TNULL->color = NEGRO;
    TNULL->izq = TNULL->der = nullptr;
    raiz = TNULL;
}

// Compara por fecha y hora; si empatan, por id
bool ArbolRB::esMenor(const Pedido* a, const Pedido* b)
{
    if (a->fechaHora != b->fechaHora)
        return a->fechaHora < b->fechaHora;
    return a->idPedido < b->idPedido;
}

NodoRB* ArbolRB::minimo(NodoRB* n) const
{
    while (n->izq != TNULL) n = n->izq;
    return n;
}

NodoRB* ArbolRB::maximo(NodoRB* n) const
{
    while (n->der != TNULL) n = n->der;
    return n;
}

// Rotaciones

void ArbolRB::rotacionIzquierda(NodoRB* x)
{
    NodoRB* y = x->der;
    x->der = y->izq;
    if (y->izq != TNULL) y->izq->padre = x;
    y->padre = x->padre;
    if (x->padre == nullptr) raiz = y;
    else if (x == x->padre->izq) x->padre->izq = y;
    else x->padre->der = y;
    y->izq = x;
    x->padre = y;
}

void ArbolRB::rotacionDerecha(NodoRB* x)
{
    NodoRB* y = x->izq;
    x->izq = y->der;
    if (y->der != TNULL) y->der->padre = x;
    y->padre = x->padre;
    if (x->padre == nullptr) raiz = y;
    else if (x == x->padre->der) x->padre->der = y;
    else x->padre->izq = y;
    y->der = x;
    x->padre = y;
}

// Insercion

NodoRB* ArbolRB::insertarBST(Pedido* p)
{
    NodoRB* nodo = new NodoRB(p);
    nodo->izq = TNULL;
    nodo->der = TNULL;
    NodoRB* y = nullptr;
    NodoRB* x = raiz;
    while (x != TNULL)
    {
        y = x;
        if (esMenor(p, x->pedido)) x = x->izq;
        else x = x->der;
    }
    nodo->padre = y;
    if (y == nullptr) raiz = nodo;
    else if (esMenor(p, y->pedido)) y->izq = nodo;
    else y->der = nodo;
    return nodo;
}

void ArbolRB::repararInsercion(NodoRB* k)
{
    // Si el nodo es la raiz, se pinta de negro
    if (k->padre == nullptr)
    {
        k->color = NEGRO;
        return;
    }
    if (k->padre->padre == nullptr)
        return;

    NodoRB* u;
    while (k->padre->color == ROJO)
    {
        if (k->padre == k->padre->padre->der)
        {
            u = k->padre->padre->izq; // Tio
            if (u->color == ROJO) // Caso 1
            {
                u->color = NEGRO;
                k->padre->color = NEGRO;
                k->padre->padre->color = ROJO;
                k = k->padre->padre;
            }
            else
            {
                if (k == k->padre->izq) // Caso 2
                {
                    k = k->padre;
                    rotacionDerecha(k);
                }
                k->padre->color = NEGRO; // Caso 3
                k->padre->padre->color = ROJO;
                rotacionIzquierda(k->padre->padre);
            }
        }
        else // Simetrico
        {
            u = k->padre->padre->der;
            if (u->color == ROJO)
            {
                u->color = NEGRO;
                k->padre->color = NEGRO;
                k->padre->padre->color = ROJO;
                k = k->padre->padre;
            }
            else
            {
                if (k == k->padre->der)
                {
                    k = k->padre;
                    rotacionIzquierda(k);
                }
                k->padre->color = NEGRO;
                k->padre->padre->color = ROJO;
                rotacionDerecha(k->padre->padre);
            }
        }
        if (k == raiz) break;
    }
    raiz->color = NEGRO;
}

void ArbolRB::insertar(Pedido* p)
{
    NodoRB* nuevo = insertarBST(p);
    repararInsercion(nuevo);
}

// Eliminacion

void ArbolRB::transplantar(NodoRB* u, NodoRB* v)
{
    if (u->padre == nullptr) raiz = v;
    else if (u == u->padre->izq) u->padre->izq = v;
    else u->padre->der = v;
    v->padre = u->padre;
}

NodoRB* ArbolRB::buscarNodo(const Pedido* p) const
{
    NodoRB* x = raiz;
    while (x != TNULL)
    {
        if (esMenor(p, x->pedido)) x = x->izq;
        else if (esMenor(x->pedido, p)) x = x->der;
        else return x;
    }
    return TNULL;
}

void ArbolRB::eliminarNodoHelper(NodoRB* z)
{
    NodoRB* x;
    NodoRB* y = z;
    Color colorOriginalY = y->color;

    if (z->izq == TNULL)
    {
        x = z->der;
        transplantar(z, z->der);
    }
    else if (z->der == TNULL)
    {
        x = z->izq;
        transplantar(z, z->izq);
    }
    else
    {
        y = minimo(z->der);
        colorOriginalY = y->color;
        x = y->der;
        if (y->padre == z)
            x->padre = y;
        else
        {
            transplantar(y, y->der);
            y->der = z->der;
            y->der->padre = y;
        }
        transplantar(z, y);
        y->izq = z->izq;
        y->izq->padre = y;
        y->color = z->color;
    }
    delete z;
    if (colorOriginalY == NEGRO)
        repararEliminacion(x);
}

void ArbolRB::repararEliminacion(NodoRB* x)
{
    NodoRB* s;
    while (x != raiz && x->color == NEGRO)
    {
        if (x == x->padre->izq)
        {
            s = x->padre->der;
            if (s->color == ROJO) // Caso 1
            {
                s->color = NEGRO;
                x->padre->color = ROJO;
                rotacionIzquierda(x->padre);
                s = x->padre->der;
            }
            if (s->izq->color == NEGRO && s->der->color == NEGRO) // Caso 2
            {
                s->color = ROJO;
                x = x->padre;
            }
            else
            {
                if (s->der->color == NEGRO) // Caso 3
                {
                    s->izq->color = NEGRO;
                    s->color = ROJO;
                    rotacionDerecha(s);
                    s = x->padre->der;
                }
                s->color = x->padre->color; // Caso 4
                x->padre->color = NEGRO;
                s->der->color = NEGRO;
                rotacionIzquierda(x->padre);
                x = raiz;
            }
        }
        else // Simetrico
        {
            s = x->padre->izq;
            if (s->color == ROJO)
            {
                s->color = NEGRO;
                x->padre->color = ROJO;
                rotacionDerecha(x->padre);
                s = x->padre->izq;
            }
            if (s->der->color == NEGRO && s->izq->color == NEGRO)
            {
                s->color = ROJO;
                x = x->padre;
            }
            else
            {
                if (s->izq->color == NEGRO)
                {
                    s->der->color = NEGRO;
                    s->color = ROJO;
                    rotacionIzquierda(s);
                    s = x->padre->izq;
                }
                s->color = x->padre->color;
                x->padre->color = NEGRO;
                s->izq->color = NEGRO;
                rotacionDerecha(x->padre);
                x = raiz;
            }
        }
    }
    x->color = NEGRO;
}

bool ArbolRB::eliminar(const Pedido* p)
{
    NodoRB* z = buscarNodo(p);
    if (z == TNULL)
        return false;
    eliminarNodoHelper(z);
    return true;
}

// Consultas

// Recorrido in-order con limite
void ArbolRB::inordenHelper(NodoRB* n, Pedido** salida, int limite, int& k) const
{
    if (n == TNULL || k >= limite) return;
    inordenHelper(n->izq, salida, limite, k);
    if (k < limite)
        salida[k++] = n->pedido;
    inordenHelper(n->der, salida, limite, k);
}

int ArbolRB::primerosN(int n, Pedido** salida) const
{
    int k = 0;
    inordenHelper(raiz, salida, n, k);
    return k;
}

// Recorrido con poda de las ramas fuera del rango
void ArbolRB::rangoHelper(NodoRB* n, long long desde, long long hasta, int& cantidad, long long& monto) const
{
    if (n == TNULL) return;
    long long f = n->pedido->fechaHora;
    if (f >= desde)
        rangoHelper(n->izq, desde, hasta, cantidad, monto);
    if (f >= desde && f <= hasta)
    {
        cantidad++;
        monto += n->pedido->montoCentavos;
    }
    if (f <= hasta)
        rangoHelper(n->der, desde, hasta, cantidad, monto);
}

void ArbolRB::consultarRango(long long desde, long long hasta, int& cantidad, long long& montoCentavos) const
{
    cantidad = 0;
    montoCentavos = 0;
    rangoHelper(raiz, desde, hasta, cantidad, montoCentavos);
}

int ArbolRB::contarHelper(NodoRB* n) const
{
    if (n == TNULL) return 0;
    return 1 + contarHelper(n->izq) + contarHelper(n->der);
}

int ArbolRB::contarNodos() const
{
    return contarHelper(raiz);
}

// Validacion

int ArbolRB::validarAlturaNegra(NodoRB* n) const
{
    if (n == TNULL) return 1;
    if (n->color == ROJO && (n->izq->color == ROJO || n->der->color == ROJO))
        return -1;
    int izq = validarAlturaNegra(n->izq);
    int der = validarAlturaNegra(n->der);
    if (izq == -1 || der == -1 || izq != der)
        return -1;
    return izq + (n->color == NEGRO ? 1 : 0);
}

bool ArbolRB::verificarOrden(NodoRB* n, Pedido*& anterior) const
{
    if (n == TNULL) return true;
    if (!verificarOrden(n->izq, anterior)) return false;
    if (anterior != nullptr && !esMenor(anterior, n->pedido)) return false;
    anterior = n->pedido;
    return verificarOrden(n->der, anterior);
}

int ArbolRB::alturaNegra() const
{
    return validarAlturaNegra(raiz);
}

bool ArbolRB::esValidoRB() const
{
    if (raiz->color != NEGRO) return false;
    Pedido* anterior = nullptr;
    return validarAlturaNegra(raiz) != -1 && verificarOrden(raiz, anterior);
}

// Destruccion

void ArbolRB::destruirArbol(NodoRB* n)
{
    if (n == TNULL) return;
    destruirArbol(n->izq);
    destruirArbol(n->der);
    delete n;
}

ArbolRB::~ArbolRB()
{
    destruirArbol(raiz);
    delete TNULL;
}
