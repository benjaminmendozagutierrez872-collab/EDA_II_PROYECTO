#include <iostream>
#include "GestorPedidos.h"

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
            case 1: case 2: case 3: case 4: case 5:
            case 6: case 7: case 8: case 9: case 10:
                cout << "Opcion pendiente de implementar.\n";
                break;
            default: cout << "Opcion no valida.\n";
        }
    }
    return 0;
}
