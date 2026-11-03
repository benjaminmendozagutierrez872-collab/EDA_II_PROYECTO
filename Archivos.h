#ifndef ARCHIVOS_H
#define ARCHIVOS_H

#include <string>

using namespace std;

// Archivos: lectura y validacion del CSV, y generador de archivos de prueba.

// Genera un CSV con 'cantidad' pedidos validos. Semilla fija -> siempre el mismo archivo.
// Devuelve false si no se pudo crear el archivo.
bool generarCSV(const string& ruta, int cantidad, unsigned int semilla);

#endif // ARCHIVOS_H
