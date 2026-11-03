#include <iostream>
#include <iomanip>
#include <chrono>
#include "GestorPedidos.h"
#include "Archivos.h"

using namespace std;

int main()
{
    int opcion = -1;
    while (opcion != 0)
    {
        cout << "\n===== SISTEMA DE GESTION LOGISTICA DE PEDIDOS =====\n";
        cout << " 1. Carga masiva desde archivo\n";
        cout << " 2. Registrar nuevo pedido\n";
        cout << " 3. Buscar pedido por ID\n";
        cout << " 4. Despachar siguiente lote\n";
        cout << " 5. Consulta ordenada por fecha (primeros 30)\n";
        cout << " 6. Consulta por rango de fechas\n";
        cout << " 7. Actualizar estado de un pedido\n";
        cout << " 8. Cancelar pedido\n";
        cout << " 9. Estadisticas generales\n";
        cout << "10. Generar archivos de prueba (CSV)\n";
        cout << " 0. Salir\n";
        cout << "Opcion: ";

        if (!(cin >> opcion))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            opcion = -1;
            cout << "Entrada invalida.\n";
            continue;
        }

        switch (opcion)
        {
            case 0:  cout << "Hasta luego.\n"; break;
            case 1:
            {
                // Etapa 2: solo lee y valida. Cuando exista el Gestor, los pedidos pasaran a las estructuras.
                string ruta;
                cout << "Ruta del archivo (ej: datos/pedidos_masivo.csv): ";
                cin >> ruta;

                int validos, invalidos;
                auto inicio = chrono::steady_clock::now();
                Pedido** pedidos = leerCSV(ruta, validos, invalidos);
                auto fin = chrono::steady_clock::now();

                if (pedidos == nullptr)
                {
                    cout << "Error: no se pudo abrir " << ruta << "\n";
                    break;
                }
                double ms = chrono::duration<double, milli>(fin - inicio).count();
                cout << "Pedidos validos: " << validos << " | Lineas invalidas: " << invalidos
                     << " | Tiempo: " << fixed << setprecision(3) << ms << " ms\n";

                // Todavia no hay estructuras: liberar todo para no tener fugas
                for (int i = 0; i < validos; i++)
                    delete pedidos[i];
                delete[] pedidos;
                break;
            }
            case 2: case 3: case 4: case 5:
            case 6: case 7: case 8: case 9:
                cout << "Opcion pendiente de implementar.\n";
                break;
            case 10:
                if (generarCSV("datos/pedidos_pequeno.csv", 30, 2026) &&
                    generarCSV("datos/pedidos_masivo.csv", 10000, 2026))
                    cout << "Archivos generados: datos/pedidos_pequeno.csv (30) y datos/pedidos_masivo.csv (10000)\n";
                else
                    cout << "Error: no se pudieron crear los archivos (existe la carpeta datos/?)\n";
                break;
            default: cout << "Opcion no valida.\n";
        }
    }
    return 0;
}
