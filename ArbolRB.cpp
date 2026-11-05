#include "ArbolRB.h"

ArbolRB::ArbolRB()
{
    TNULL = new NodoRB(nullptr); // centinela: hoja negra compartida
    TNULL->color = NEGRO;
    TNULL->izq = TNULL->der = nullptr;
    raiz = TNULL;
}

// Clave compuesta: primero la fecha; si empata, el id. Asi no hay claves repetidas.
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

// ===================== ROTACIONES (igual que en clase) =====================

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

// ===================== INSERCION =====================

// Insercion BST normal: el nodo nuevo entra ROJO como hoja.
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
    // Correccion del bug de clase: si k es la raiz no tiene padre (leer k->padre->color fallaria)
    if (k->padre == nullptr)
    {
        k->color = NEGRO;
        return;
    }
    if (k->padre->padre == nullptr) // el padre es la raiz (negra): no hay nada que reparar
        return;

    NodoRB* u;
    while (k->padre->color == ROJO)
    {
        if (k->padre == k->padre->padre->der)
        {
            u = k->padre->padre->izq; // Tio
            if (u->color == ROJO)     // Caso 1: tio rojo -> recolorear y subir
            {
                u->color = NEGRO;
                k->padre->color = NEGRO;
                k->padre->padre->color = ROJO;
                k = k->padre->padre;
            }
            else
            {
                if (k == k->padre->izq) // Caso 2: triangulo -> convertir en linea
                {
                    k = k->padre;
                    rotacionDerecha(k);
                }
                k->padre->color = NEGRO; // Caso 3: linea -> rotar el abuelo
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

// ===================== CONSULTAS =====================

// In-order (izq, nodo, der) que se corta al llegar a 'limite'.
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

// Poda: si la fecha del nodo es < desde, todo su subarbol izquierdo tambien lo es -> no bajar.
// Si es > hasta, todo su subarbol derecho tambien lo es -> no bajar.
// (Se usa >= y <= porque puede haber fechas iguales a ambos lados, con distinto id.)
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

// ===================== VALIDACION =====================

// Devuelve la altura negra del subarbol, o -1 si hay dos rojos seguidos
// o si los dos lados tienen distinta cantidad de nodos negros.
int ArbolRB::validarAlturaNegra(NodoRB* n) const
{
    if (n == TNULL) return 1; // las hojas (TNULL) son negras
    if (n->color == ROJO && (n->izq->color == ROJO || n->der->color == ROJO))
        return -1;
    int izq = validarAlturaNegra(n->izq);
    int der = validarAlturaNegra(n->der);
    if (izq == -1 || der == -1 || izq != der)
        return -1;
    return izq + (n->color == NEGRO ? 1 : 0);
}

// In-order: cada pedido debe ser mayor que el anterior.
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
    if (raiz->color != NEGRO) return false;   // la raiz es negra (TNULL tambien)
    Pedido* anterior = nullptr;
    return validarAlturaNegra(raiz) != -1 && verificarOrden(raiz, anterior);
}

// ===================== DESTRUCCION =====================

// Post-orden: borra hijos y luego el nodo. Nunca toca el Pedido.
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
