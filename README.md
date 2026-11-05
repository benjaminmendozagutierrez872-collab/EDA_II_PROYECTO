# EDA II - Sistema de Gestion Logistica de Pedidos (E-Commerce)

Proyecto de Estructuras de Datos II - Universidad de Lima. Docente: Willy Ugarte, Ph.D.

Tabla Hash, Max-Heap indexado y Arbol Red-Black implementados desde cero en C++17, con punteros y
memoria dinamica (sin contenedores de la STL).

## Integrantes

| Nombre | Codigo |
|---|---|
| Benjamin Mendoza Gutierrez | 20246405 |
| Jose Ariel Ramos Garcia | 20245821 |

## Como compilar (Code::Blocks)

1. Abrir `ProyectoEDA2.cbp` con Code::Blocks 20.03 (compilador GNU GCC / MinGW).
2. Elegir el target en el desplegable **Build target**:
   - **Debug**: para probar (`-g`).
   - **Release**: para las mediciones del informe (`-O2`).
3. Compilar y ejecutar con **F9** (Build and run). Para recompilar todo: **Ctrl+F11**.

Opciones ya configuradas en el `.cbp`: `-std=c++17 -Wall -Wextra` y `-static` (el `.exe` funciona tambien
fuera de Code::Blocks). Compila sin warnings.

## Como ejecutar

- Desde Code::Blocks (F9): se ejecuta en la carpeta del proyecto, asi que las rutas `datos/...` funcionan.
- Desde una consola, parado en la carpeta del proyecto:
  ```
  bin\Release\ProyectoEDA2.exe
  ```
  (si se ejecuta desde otra carpeta, no encontrara `datos/` ni `informe/`).
- Si faltan los CSV, usar la opcion 10 para generarlos.

## Menu

| Opcion | Que hace | Estructura |
|---|---|---|
| 1 | Carga masiva desde CSV (ej: `datos/pedidos_masivo.csv`). Salta lineas invalidas y duplicados con aviso | Hash + Arbol + Heap (heapify) |
| 2 | Registrar un pedido nuevo (se valida igual que el CSV) | Hash + Arbol + Heap |
| 3 | Buscar pedido por ID (ej: `PD-000001`) | Hash, O(1) |
| 4 | Despachar los N pedidos mas urgentes (pasan a EnTransito) | Heap, O(N log n) |
| 5 | Consulta ordenada por fecha: primeros 30 | Arbol, in-order |
| 6 | Consulta por rango de fechas (AAAA-MM-DD): cantidad y monto | Arbol, O(log n + k) |
| 7 | Actualizar estado: Pendiente -> EnTransito -> Entregado (o Cancelado) | Hash + Heap |
| 8 | Cancelar pedido (solo Pendiente o EnTransito): se elimina del sistema | las tres |
| 9 | Estadisticas: total, pendientes por despachar y monto total | O(1) |
| 10 | Generar `datos/pedidos_pequeno.csv` (30) y `datos/pedidos_masivo.csv` (10 000) | - |
| 0 | Salir | - |

Opciones ocultas (para el informe):

- **98**: benchmark (tabla de tiempos, efecto del volumen hasta 1 000 000 de pedidos y memoria). Agrega los
  resultados al final de `informe/resultados.md`. Ejecutar en Release; tarda ~1 minuto.
- **99**: diagnostico. Compara la hash con suma ASCII vs polinomial, verifica el Heap y el Arbol RB, y hace una
  prueba de estres de 1 000 cancelaciones sobre una copia.

## Formato del CSV

```
idPedido,dniCliente,tipoEnvio,nivelPrioridad,montoDolares,fecha,hora,estado
PD-000001,45879123,Normal,1,45.50,2026-06-01,08:30:00,Pendiente
```

Estados validos: `Pendiente`, `EnTransito`, `Entregado`.

## Archivos

| Archivo | Contenido |
|---|---|
| `main.cpp` | Menu (solo interfaz) |
| `Pedido.h/.cpp` | Datos del pedido, fechas y montos |
| `TablaHash.h/.cpp` | Tabla hash con encadenamiento y rehash |
| `MaxHeap.h/.cpp` | Max-Heap indexado (cola de despacho) |
| `ArbolRB.h/.cpp` | Arbol Red-Black por (fechaHora, idPedido) |
| `GestorPedidos.h/.cpp` | Dueno de los pedidos; coordina las tres estructuras |
| `Archivos.h/.cpp` | Lectura/validacion del CSV y generador de datos |
| `Benchmark.h/.cpp` | Opcion 98 |
| `datos/` | CSV de prueba (`pedidos_pequeno`, `pedidos_masivo`, `pedidos_errores`) |
| `informe/` | Informe IEEE (`informe.docx`), resultados, guion y preguntas de sustentacion |
| `referencia_clase/` | Codigo de clase usado como referencia de estilo (no se compila) |

Para regenerar el informe: `python informe/generar_informe.py --word` (requiere `pip install python-docx matplotlib`).
