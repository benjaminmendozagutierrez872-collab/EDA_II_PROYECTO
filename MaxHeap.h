#ifndef MAXHEAP_H
#define MAXHEAP_H

#include <string>
#include "Pedido.h"

using namespace std;

// Max-Heap de pedidos pendientes por prioridad

class MaxHeap
{
private:
    Pedido** arreglo;
    int capacidad;
    int tamano;

    static bool mayorQue(const Pedido* a, const Pedido* b);
    void intercambiar(int i, int j);
    void siftUp(int i);
    void siftDown(int i, int n);
    void asegurarCapacidad(int minimo);

public:
    MaxHeap(int capacidadInicial = 16);
    ~MaxHeap();
    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    void insertar(Pedido* p);
    Pedido* extraerMax();
    Pedido* eliminarEnIndice(int i);
    void construirHeapify(Pedido** pedidos, int n);

    bool verificar(string& error) const;
    int getTamano() const { return tamano; }
    int getCapacidad() const { return capacidad; }
    bool estaVacio() const { return tamano == 0; }
};

#endif // MAXHEAP_H
