#ifndef MAXHEAP_H
#define MAXHEAP_H

#include <string>
#include "Pedido.h"

using namespace std;

// MaxHeap: cola de despacho por prioridad. Arreglo dinamico propio de Pedido*.
// Heap indexado: cada Pedido guarda su posicion en indiceHeap (-1 si no esta en el heap).
// Hijos de i: 2i+1 y 2i+2. Padre de i: (i-1)/2. Nunca libera los Pedido.

class MaxHeap
{
private:
    Pedido** arreglo;
    int capacidad;
    int tamano;

    static bool mayorQue(const Pedido* a, const Pedido* b); // true si 'a' debe salir antes que 'b'
    void intercambiar(int i, int j);                        // unico lugar que mueve elementos
    void siftUp(int i);
    void siftDown(int i, int n);
    void asegurarCapacidad(int minimo);                      // duplica el arreglo si hace falta

public:
    MaxHeap(int capacidadInicial = 16);
    ~MaxHeap();
    MaxHeap(const MaxHeap&) = delete;
    MaxHeap& operator=(const MaxHeap&) = delete;

    void insertar(Pedido* p);                       // O(log n)
    Pedido* extraerMax();                           // O(log n), nullptr si esta vacio
    Pedido* eliminarEnIndice(int i);                // O(log n), "borrado de un indice"
    void construirHeapify(Pedido** pedidos, int n); // agrega n pedidos y aplica Floyd: O(N)

    bool verificar(string& error) const;            // propiedad de max-heap + indiceHeap correctos
    int getTamano() const { return tamano; }
    int getCapacidad() const { return capacidad; }
    bool estaVacio() const { return tamano == 0; }
};

#endif // MAXHEAP_H
