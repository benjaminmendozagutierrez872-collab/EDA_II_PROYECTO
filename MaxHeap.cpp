#include "MaxHeap.h"

// Compara prioridad, luego fecha y luego id
bool MaxHeap::mayorQue(const Pedido* a, const Pedido* b)
{
    if (a->nivelPrioridad != b->nivelPrioridad)
        return a->nivelPrioridad > b->nivelPrioridad;
    if (a->fechaHora != b->fechaHora)
        return a->fechaHora < b->fechaHora;
    return a->idPedido < b->idPedido;
}

// Intercambia dos posiciones
void MaxHeap::intercambiar(int i, int j)
{
    Pedido* temp = arreglo[i];
    arreglo[i] = arreglo[j];
    arreglo[j] = temp;
    arreglo[i]->indiceHeap = i;
    arreglo[j]->indiceHeap = j;
}

// Sube el elemento
void MaxHeap::siftUp(int i)
{
    while (i > 0)
    {
        int padre = (i - 1) / 2;
        if (!mayorQue(arreglo[i], arreglo[padre]))
            break;
        intercambiar(i, padre);
        i = padre;
    }
}

// Baja el elemento
void MaxHeap::siftDown(int i, int n)
{
    while (true)
    {
        int maxIndex = i;
        int izq = 2 * i + 1;
        int der = 2 * i + 2;
        if (izq < n && mayorQue(arreglo[izq], arreglo[maxIndex]))
            maxIndex = izq;
        if (der < n && mayorQue(arreglo[der], arreglo[maxIndex]))
            maxIndex = der;
        if (maxIndex == i)
            break;
        intercambiar(i, maxIndex);
        i = maxIndex;
    }
}

void MaxHeap::asegurarCapacidad(int minimo)
{
    if (minimo <= capacidad)
        return;
    int nuevaCapacidad = capacidad;
    while (nuevaCapacidad < minimo)
        nuevaCapacidad *= 2;
    Pedido** nuevo = new Pedido*[nuevaCapacidad];
    for (int i = 0; i < tamano; i++)
        nuevo[i] = arreglo[i];
    delete[] arreglo;
    arreglo = nuevo;
    capacidad = nuevaCapacidad;
}

MaxHeap::MaxHeap(int capacidadInicial)
{
    capacidad = (capacidadInicial < 1) ? 1 : capacidadInicial;
    tamano = 0;
    arreglo = new Pedido*[capacidad];
}

void MaxHeap::insertar(Pedido* p)
{
    asegurarCapacidad(tamano + 1);
    arreglo[tamano] = p;
    p->indiceHeap = tamano;
    tamano++;
    siftUp(tamano - 1);
}

Pedido* MaxHeap::extraerMax()
{
    if (tamano == 0)
        return nullptr;
    return eliminarEnIndice(0);
}

// Elimina la posicion i
Pedido* MaxHeap::eliminarEnIndice(int i)
{
    if (i < 0 || i >= tamano)
        return nullptr;
    Pedido* sacado = arreglo[i];
    tamano--;
    if (i != tamano)
    {
        arreglo[i] = arreglo[tamano];
        arreglo[i]->indiceHeap = i;
        siftUp(i);
        siftDown(i, tamano);
    }
    sacado->indiceHeap = -1;
    return sacado;
}

// Construye el heap (heapify)
void MaxHeap::construirHeapify(Pedido** pedidos, int n)
{
    asegurarCapacidad(tamano + n);
    for (int k = 0; k < n; k++)
    {
        arreglo[tamano] = pedidos[k];
        pedidos[k]->indiceHeap = tamano;
        tamano++;
    }
    for (int i = tamano / 2 - 1; i >= 0; i--)
        siftDown(i, tamano);
}

bool MaxHeap::verificar(string& error) const
{
    for (int i = 0; i < tamano; i++)
    {
        if (arreglo[i]->indiceHeap != i)
        {
            error = "indiceHeap incorrecto en la posicion " + to_string(i) + " (" + arreglo[i]->idPedido + ")";
            return false;
        }
        if (i > 0 && mayorQue(arreglo[i], arreglo[(i - 1) / 2]))
        {
            error = "el hijo " + arreglo[i]->idPedido + " es mayor que su padre (posicion " + to_string(i) + ")";
            return false;
        }
    }
    return true;
}

MaxHeap::~MaxHeap()
{
    delete[] arreglo;
}
