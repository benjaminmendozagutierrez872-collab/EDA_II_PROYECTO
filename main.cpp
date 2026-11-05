#include <iostream>
#include <iomanip>
#include "GestorPedidos.h"
#include "Archivos.h"
#include "Benchmark.h"

using namespace std;

int main()
{
    GestorPedidos gestor;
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
                string ruta;
                cout << "Ruta del archivo (ej: datos/pedidos_masivo.csv): ";
                cin >> ruta;

                int validos, invalidos, duplicados;
                double ms;
                if (!gestor.cargarCSV(ruta, validos, invalidos, duplicados, ms))
                {
                    cout << "Error: no se pudo abrir " << ruta << "\n";
                    break;
                }
                cout << "Validos: " << validos << " | Invalidos: " << invalidos
                     << " | Duplicados: " << duplicados
                     << " | Tiempo: " << fixed << setprecision(3) << ms << " ms\n";
                break;
            }
            case 2:
            {
                // Se arma una linea CSV con lo ingresado y se valida con el mismo parser del lector
                string campo[8];
                const char* nombre[8] = { "ID (PD-xxxxxx)", "DNI (8 digitos)", "Tipo (Normal/Express/SameDay)",
                                          "Prioridad (1-10)", "Monto (ej: 45.50)", "Fecha (AAAA-MM-DD)",
                                          "Hora (hh:mm:ss)", "Estado (Pendiente/EnTransito/Entregado)" };
                string linea;
                for (int i = 0; i < 8; i++)
                {
                    cout << nombre[i] << ": ";
                    cin >> campo[i];
                    linea += (i == 0 ? "" : ",") + campo[i];
                }
                Pedido datos;
                string motivo;
                if (!parsearLinea(linea, datos, motivo))
                {
                    cout << "Error: " << motivo << "\n";
                    break;
                }
                double micros;
                if (!gestor.registrar(datos, micros))
                    cout << "Error: ya existe un pedido con id " << datos.idPedido << "\n";
                else
                    cout << "Pedido registrado.\n";
                cout << "Tiempo: " << fixed << setprecision(3) << micros << " microsegundos\n";
                break;
            }
            case 3:
            {
                string id;
                cout << "ID del pedido (ej: PD-000001): ";
                cin >> id;

                double micros;
                Pedido* p = gestor.buscarPedido(id, 10000, micros);
                if (p == nullptr)
                    cout << "Pedido no encontrado\n";
                else
                    mostrarPedido(*p);
                cout << "Tiempo promedio (10000 busquedas): " << fixed << setprecision(4)
                     << micros << " microsegundos\n";
                break;
            }
            case 4:
            {
                int n;
                cout << "Cantidad de pedidos a despachar: ";
                if (!(cin >> n) || n <= 0)
                {
                    cin.clear();
                    cin.ignore(10000, '\n');
                    cout << "Cantidad invalida.\n";
                    break;
                }
                int pendientes = gestor.getPendientes();
                int aDespachar = (n < pendientes) ? n : pendientes; // no pedir mas memoria de la necesaria
                Pedido** lote = new Pedido*[aDespachar > 0 ? aDespachar : 1];
                double micros;
                int despachados = gestor.despachar(aDespachar, lote, micros);
                for (int i = 0; i < despachados; i++) // se imprime fuera de la medicion
                    mostrarPedido(*lote[i]);
                delete[] lote; // solo el arreglo
                if (despachados < n)
                    cout << "Solo habia " << despachados << " pedidos pendientes.\n";
                cout << "Despachados: " << despachados << " | Tiempo: " << fixed << setprecision(3)
                     << micros << " microsegundos\n";
                break;
            }
            case 5:
            {
                Pedido* primeros[30];
                double micros;
                int n = gestor.primerosPorFecha(30, primeros, micros);
                if (n == 0)
                    cout << "No hay pedidos cargados.\n";
                for (int i = 0; i < n; i++) // se imprime fuera de la medicion
                    mostrarPedido(*primeros[i]);
                cout << "Mostrados: " << n << " | Tiempo promedio: " << fixed << setprecision(3)
                     << micros << " microsegundos\n";
                break;
            }
            case 6:
            {
                string fechaInicio, fechaFin;
                cout << "Fecha inicial (AAAA-MM-DD): ";
                cin >> fechaInicio;
                cout << "Fecha final (AAAA-MM-DD): ";
                cin >> fechaFin;
                if (!fechaValida(fechaInicio) || !fechaValida(fechaFin))
                {
                    cout << "Error: fecha invalida.\n";
                    break;
                }
                if (fechaInicio > fechaFin) // con formato AAAA-MM-DD el orden de texto es el cronologico
                {
                    cout << "Error: la fecha inicial es posterior a la final.\n";
                    break;
                }
                int cantidad;
                long long monto;
                double micros;
                gestor.consultarRango(fechaInicio, fechaFin, cantidad, monto, micros);
                cout << "Pedidos en el rango: " << cantidad << " | Monto total: $" << centavosTexto(monto)
                     << " | Tiempo promedio: " << fixed << setprecision(3) << micros << " microsegundos\n";
                break;
            }
            case 7:
            {
                string id, nuevoEstado, error;
                cout << "ID del pedido: ";
                cin >> id;
                cout << "Nuevo estado (EnTransito/Entregado/Cancelado): ";
                cin >> nuevoEstado;
                double micros;
                if (gestor.actualizarEstado(id, nuevoEstado, error, micros))
                    cout << (nuevoEstado == "Cancelado" ? "Pedido cancelado y eliminado del sistema.\n"
                                                        : "Estado actualizado a " + nuevoEstado + ".\n");
                else
                    cout << "Error: " << error << "\n";
                cout << "Tiempo: " << fixed << setprecision(3) << micros << " microsegundos\n";
                break;
            }
            case 8:
            {
                string id, error;
                cout << "ID del pedido a cancelar: ";
                cin >> id;
                double micros;
                if (gestor.cancelar(id, error, micros))
                    cout << "Pedido cancelado y eliminado del sistema.\n";
                else
                    cout << "Error: " << error << "\n";
                cout << "Tiempo: " << fixed << setprecision(3) << micros << " microsegundos\n";
                break;
            }
            case 9:
                cout << "Total de pedidos: " << gestor.getTotalPedidos() << "\n";
                cout << "Pendientes por despachar: " << gestor.getPendientes() << "\n";
                cout << "Monto total: $" << centavosTexto(gestor.getMontoTotalCentavos()) << "\n";
                break;
            case 98: // oculta: benchmark del informe (usa sus propios Gestor, no toca este)
                ejecutarBenchmark();
                break;
            case 99: // oculta: experimento del informe
                gestor.mostrarDiagnostico();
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
