#ifndef ARCHIVOS_H
#define ARCHIVOS_H

#include <string>
#include "Pedido.h"

using namespace std;

// Lectura del CSV y generador de archivos de prueba

// Valida una linea del CSV
bool parsearLinea(const string& linea, Pedido& p, string& motivo);

// Lee el CSV y devuelve los pedidos validos
Pedido** leerCSV(const string& ruta, int& cantidad, int& invalidos);

// Genera un CSV de prueba
bool generarCSV(const string& ruta, int cantidad, unsigned int semilla);

#endif // ARCHIVOS_H
