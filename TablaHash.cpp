#include "TablaHash.h"

// ===================== FUNCIONES HASH =====================

// La de clase: suma ASCII. "Amor" y "Roma" (o PD-000012 y PD-000021) caen en el mismo bucket.
int TablaHash::hashSumaASCII(const string& clave) const
{
    int suma = 0;
    for (char c : clave)
        suma += c;
    return suma % capacidad;
}

// Polinomial (Horner): h = h*31 + c. La posicion del caracter importa -> muchas menos colisiones.
// Se aplica el modulo en cada paso para que no se desborde.
int TablaHash::hashPolinomial(const string& clave) const
{
    long long h = 0;
    for (char c : clave)
        h = (h * 31 + (unsigned char)c) % capacidad;
    return (int)h;
}

int TablaHash::funcionHash(const string& clave) const
{
    if (tipo == HASH_SUMA_ASCII)
        return hashSumaASCII(clave);
    return hashPolinomial(clave);
}

// ===================== PRIMOS Y REHASH =====================

bool TablaHash::esPrimo(int n)
{
    if (n < 2) return false;
    for (int d = 2; (long long)d * d <= n; d++)
        if (n % d == 0) return false;
    return true;
}

int TablaHash::siguientePrimo(int n)
{
    while (!esPrimo(n))
        n++;
    return n;
}

// Crea una tabla del doble (primo) y mueve cada nodo a su nuevo bucket (no crea nodos nuevos).
void TablaHash::rehash()
{
    NodoHash** vieja = tabla;
    int capacidadVieja = capacidad;

    capacidad = siguientePrimo(2 * capacidadVieja);
    tabla = new NodoHash*[capacidad];
    for (int i = 0; i < capacidad; i++)
        tabla[i] = nullptr;

    colisiones = 0; // se recuentan con la nueva capacidad
    for (int i = 0; i < capacidadVieja; i++)
    {
        NodoHash* actual = vieja[i];
        while (actual != nullptr)
        {
            NodoHash* sig = actual->siguiente;
            int indice = funcionHash(actual->pedido->idPedido);
            if (tabla[indice] != nullptr)
                colisiones++;
            actual->siguiente = tabla[indice]; // insercion al inicio
            tabla[indice] = actual;
            actual = sig;
        }
    }
    delete[] vieja;
}

// ===================== OPERACIONES =====================

TablaHash::TablaHash(int capacidadInicial, TipoHash tipoHash)
{
    capacidad = siguientePrimo(capacidadInicial);
    cantidad = 0;
    colisiones = 0;
    tipo = tipoHash;
    tabla = new NodoHash*[capacidad];
    for (int i = 0; i < capacidad; i++)
        tabla[i] = nullptr;
}

bool TablaHash::insertar(Pedido* p)
{
    if (buscar(p->idPedido) != nullptr)
        return false; // id duplicado

    int indice = funcionHash(p->idPedido);
    if (tabla[indice] != nullptr)
        colisiones++;
    NodoHash* nuevoNodo = new NodoHash(p);
    nuevoNodo->siguiente = tabla[indice]; // insercion al inicio de la lista
    tabla[indice] = nuevoNodo;
    cantidad++;

    if (factorCarga() > 0.75)
        rehash();
    return true;
}

Pedido* TablaHash::buscar(const string& id) const
{
    int indice = funcionHash(id);
    NodoHash* actual = tabla[indice];
    while (actual != nullptr)
    {
        if (actual->pedido->idPedido == id)
            return actual->pedido;
        actual = actual->siguiente;
    }
    return nullptr;
}

bool TablaHash::eliminar(const string& id)
{
    int indice = funcionHash(id);
    NodoHash* actual = tabla[indice];
    NodoHash* anterior = nullptr;
    while (actual != nullptr)
    {
        if (actual->pedido->idPedido == id)
        {
            if (anterior == nullptr) tabla[indice] = actual->siguiente;
            else anterior->siguiente = actual->siguiente;
            delete actual; // solo el nodo, el Pedido lo borra el Gestor
            cantidad--;
            if (tabla[indice] != nullptr) // el bucket sigue compartido
                colisiones--;
            return true;
        }
        anterior = actual;
        actual = actual->siguiente;
    }
    return false;
}

// ===================== ESTADISTICAS =====================

int TablaHash::bucketsUsados() const
{
    int usados = 0;
    for (int i = 0; i < capacidad; i++)
        if (tabla[i] != nullptr)
            usados++;
    return usados;
}

int TablaHash::cadenaMasLarga() const
{
    int maximo = 0;
    for (int i = 0; i < capacidad; i++)
    {
        int largo = 0;
        for (NodoHash* actual = tabla[i]; actual != nullptr; actual = actual->siguiente)
            largo++;
        if (largo > maximo)
            maximo = largo;
    }
    return maximo;
}

// Libera solo nodos y arreglo. No lee pedido->campo (los Pedido ya pueden estar borrados).
TablaHash::~TablaHash()
{
    for (int i = 0; i < capacidad; i++)
    {
        NodoHash* actual = tabla[i];
        while (actual != nullptr)
        {
            NodoHash* temporal = actual;
            actual = actual->siguiente;
            delete temporal;
        }
    }
    delete[] tabla;
}
