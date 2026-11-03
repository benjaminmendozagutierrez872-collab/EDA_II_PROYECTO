#ifndef ARCHIVOS_H
#define ARCHIVOS_H

#include <string>
#include "Pedido.h"

using namespace std;

// Archivos: lectura y validacion del CSV, y generador de archivos de prueba.

// Valida una linea del CSV (sin '\r'). Si es valida llena 'p' y devuelve true;
// si no, devuelve false y deja en 'motivo' la causa del error.
bool parsearLinea(const string& linea, Pedido& p, string& motivo);

// Lee el CSV y devuelve un arreglo dinamico (new[]) con un Pedido* (new) por cada linea valida.
// 'cantidad' = pedidos validos, 'invalidos' = lineas saltadas (se avisa linea y motivo).
// Devuelve nullptr si no se pudo abrir el archivo.
// Quien llama es dueno de los Pedido y del arreglo: debe hacer delete de cada uno y delete[] del arreglo.
Pedido** leerCSV(const string& ruta, int& cantidad, int& invalidos);

// Genera un CSV con 'cantidad' pedidos validos. Semilla fija -> siempre el mismo archivo.
// Devuelve false si no se pudo crear el archivo.
bool generarCSV(const string& ruta, int cantidad, unsigned int semilla);

#endif // ARCHIVOS_H
