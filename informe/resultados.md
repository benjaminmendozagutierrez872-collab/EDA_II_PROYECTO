# Resultados medidos (para el informe)

## Tabla Hash: comparacion de funciones hash (10 000 pedidos, pedidos_masivo.csv)
Medido el 2026-11-04 (compilado con -O2).

| Funcion    | Cantidad | Capacidad | Factor de carga | Colisiones | Buckets usados | Cadena mas larga | Busqueda promedio (us) |
|------------|----------|-----------|-----------------|------------|----------------|------------------|------------------------|
| Suma ASCII | 10000    | 13901     | 0.719           | 9964       | 36             | 670              | 1.7718                 |
| Polinomial | 10000    | 13901     | 0.719           | 3967       | 6033           | 4                | 0.0477                 |

Lectura: con ids tipo PD-000001 la suma ASCII solo genera ~36 valores distintos, asi que 10 000 pedidos
se amontonan en 36 buckets (cadenas de hasta 670 nodos): la busqueda degenera hacia O(n) y es ~37 veces
mas lenta. La polinomial reparte en 6033 buckets con cadenas de maximo 4 nodos: O(1) promedio.

Carga masiva (solo Hash, etapa 3): 10000 validos, 0 invalidos, 0 duplicados, ~35 ms.

## Etapa 4: Hash + MaxHeap (pedidos_masivo.csv, 10 000 pedidos, 7031 Pendiente)
Medido el 2026-11-04 (compilado con -O2), 5 ejecuciones. Repetir en Release para la tabla final.

| Operacion                                   | Ejecuciones                            | Mediana   |
|---------------------------------------------|----------------------------------------|-----------|
| Carga masiva (leer CSV + Hash + Heapify)    | 23.6, 19.2, 19.9, 19.5, 20.3 ms        | ~19.9 ms  |
| Despachar 100 (100 x extraerMax)            | 94.3, 33.6, 151.7, 55.8, 25.3 us       | ~56 us    |

Lectura: el heapify de Floyd (O(N)) casi no cambia el tiempo de carga frente a la etapa 3; lo que domina
es leer y validar el archivo. Despachar 100 cuesta O(100 log n) con n ~ 7000 (log2 n ~ 13): decenas de
microsegundos. La variacion entre ejecuciones se debe a la cache y a la resolucion del reloj, por eso se
reporta la mediana. Tras despachar, heap.verificar() (opcion 99) devuelve OK.

## Etapa 5: Arbol Red-Black (pedidos_masivo.csv, 10 000 pedidos)
Medido el 2026-11-04 (compilado con -O2), 5 ejecuciones. Cada valor ya es un promedio interno
(primeros 30: 1000 repeticiones; rango: 100 repeticiones). Repetir en Release para la tabla final.

| Operacion                                  | k (resultado) | Ejecuciones (us)                      | Mediana   |
|--------------------------------------------|---------------|---------------------------------------|-----------|
| Carga masiva (CSV + Hash + Arbol + Heapify)| 10000         | 27337, 20712, 22071, 24985, 22395     | ~22.4 ms  |
| Primeros 30 en orden (in-order con corte)  | 30            | 0.186, 0.122, 0.197, 0.123, 0.124     | ~0.12 us  |
| Rango de 1 dia (2026-06-01)                | 24            | 0.281, 0.183, 0.334, 0.195, 0.189     | ~0.20 us  |
| Rango de 1 mes (2026-03-01 a 2026-03-31)   | 834           | 12.2, 6.8, 7.0, 14.0, 7.2             | ~7.2 us   |
| Rango de todo el anio (2026)               | 10000         | 212.4, 189.5, 143.2, 206.2, 192.0     | ~192 us   |

Estado del arbol tras la carga: esValidoRB = SI, altura negra = 10, nodos = 10000 (= hash).
Comprobacion del rango (opcion 99): consultarRango con poda da lo mismo que un recorrido completo sin poda
(834 pedidos, $429399.14 en marzo).

Lectura: el costo del rango es O(log n + k): con k pequeno (1 dia) es casi solo el descenso (~log n),
y crece de forma lineal con k (1 mes ~ 834 nodos, anio completo = recorrer los 10 000). Los primeros 30
cuestan O(log n + 30) porque el in-order se corta al llegar a 30. Insertar en el arbol agrega solo
~2 ms a la carga frente a la etapa 4.

## Etapa 6: insercion individual, actualizacion y cancelacion (pedidos_masivo.csv, 10 000 pedidos)
Medido el 2026-11-04 (compilado con -O2). Repetir en Release para la tabla final.

Promedios de la prueba de estres (opcion 99, 3 ejecuciones): son los valores mas confiables porque
promedian miles de operaciones.

| Operacion                                         | Ejecuciones (us)      | Promedio  |
|---------------------------------------------------|-----------------------|-----------|
| Registro individual (Hash + Arbol + Heap), 10 000 | 0.795, 0.709, 0.747   | ~0.75 us  |
| Cancelacion (Heap + Arbol + Hash + delete), 1 000 | 0.587, 0.598, 0.595   | ~0.59 us  |

Operaciones sueltas desde el menu (una sola medicion cada una, 3 ejecuciones):

| Operacion (menu)                         | Rango observado | Mediana  |
|------------------------------------------|-----------------|----------|
| Opcion 2: registrar 1 pedido             | 0.6 - 6.3 us    | ~1.0 us  |
| Opcion 7: Pendiente -> EnTransito        | 0.6 - 1.4 us    | ~0.8 us  |
| Opcion 7: EnTransito -> Entregado        | 0.3 - 1.1 us    | ~0.6 us  |
| Opcion 8: cancelar 1 pedido              | 1.1 - 24.3 us   | ~1.8 us  |

Lectura: todas son O(log n) (Hash O(1) promedio + Heap y Arbol O(log n)), con n ~ 10 000 -> menos de 1 us.
Una medicion suelta es ruidosa: la primera operacion despues de la carga es mas lenta (cache fria) y el
reloj tiene resolucion de ~0.1 us; por eso se prefieren los promedios de la prueba de estres.

Prueba de estres (opcion 99): sobre una copia, 1000 cancelaciones al azar (120 intentos rechazados por ser
Entregado); en las 10 verificaciones (cada 100) el arbol sigue siendo RB valido, el heap cumple la
propiedad y sus indices, y hash = arbol = total, pendientes = tamano del heap, monto = suma. Todo OK.
Ademas, prueba aparte: insertar 5000 pedidos y eliminarlos todos en orden aleatorio, validando el arbol
despues de cada eliminacion: 0 fallos.

## Etapa 7: Benchmark (opcion 98) - compilado con optimizacion (Release -O2)

### Operaciones (pedidos_masivo.csv, promedio de 5 ejecuciones)

| Operacion | Tiempo (ms) | Tiempo (us) |
|---|---:|---:|
| Carga masiva (10000 pedidos) | 21.8598 | 21859.820 |
| Busqueda por ID: primero (PD-000001) | 0.0000 | 0.041 |
| Busqueda por ID: ultimo (PD-010000) | 0.0000 | 0.042 |
| Busqueda por ID: inexistente (PD-999999) | 0.0000 | 0.032 |
| Insercion individual (prom. de 100) | 0.0008 | 0.847 |
| Despacho de 100 urgentes | 0.1562 | 156.200 |
| Consulta ordenada (primeros 30) | 0.0001 | 0.129 |
| Rango: 1 semana (2026-03-02 a 2026-03-08) | 0.0015 | 1.495 |
| Rango: 1 mes (2026-03-01 a 2026-03-31) | 0.0170 | 16.973 |
| Actualizacion de 10 pedidos (Pend->EnTransito) | 0.0051 | 5.140 |
| Eliminacion de 10 pedidos (cancelar) | 0.0141 | 14.140 |

Pedidos en el rango: semana k = 215, mes k = 834.
Busquedas: promedio de 100000 repeticiones; primeros 30: de 1000; rango: de 100.

### Efecto del volumen (archivos generados, promedio de 5 ejecuciones)

| N | Carga (ms) | Busqueda (us) | Despacho 100 (ms) | Rango 1 mes (ms) | k del mes |
|---:|---:|---:|---:|---:|---:|
| 1000 | 4.9150 | 0.0570 | 0.0144 | 0.0004 | 77 |
| 10000 | 32.9822 | 0.1813 | 0.1010 | 0.0132 | 834 |
| 100000 | 511.6797 | 0.4007 | 0.3630 | 0.7957 | 8369 |
| 1000000 | 6766.8298 | 0.9774 | 0.3948 | 13.6931 | 82990 |

Busqueda = promedio de buscar 10000 ids distintos repartidos por el archivo.

### Memoria estimada con sizeof (10000 pedidos)

| Elemento | Bytes c/u | Cantidad | Total (bytes) |
|---|---:|---:|---:|
| Pedido | 160 | 10000 | 1600000 |
| NodoHash | 16 | 10000 | 160000 |
| Celda del arreglo de buckets (NodoHash*) | 8 | 13901 | 111208 |
| NodoRB (incluye TNULL) | 40 | 10001 | 400040 |
| Celda del heap (Pedido*) | 8 | 8192 (capacidad; 7031 usadas) | 65536 |
| **Total** | | | **2336784 (~2.23 MB)** |

Cada Pedido guarda 4 string (32 bytes c/u). Los textos son cortos (<= 15 caracteres), asi que caben dentro del string (optimizacion SSO) y no piden memoria extra. No se cuenta el overhead interno de cada new (~16 bytes por bloque).

### Lectura del benchmark (corrida Release del 2026-11-04)

Comparacion con la complejidad teorica:

| Operacion | Teorica | Observado | Coincide |
|---|---|---|---|
| Busqueda por ID (Hash) | O(1) promedio | 0.03-0.04 us sin importar si es el primero, el ultimo o inexistente; cadenas de max. 4 nodos | Si |
| Insercion individual | O(1) + O(log n) + O(log n) | ~0.85 us | Si |
| Despacho de 100 | O(100 log n) | 0.10-0.16 ms con n = 10 000 | Si |
| Primeros 30 | O(log n + 30) | ~0.13 us | Si |
| Rango | O(log n + k) | semana (k=215) 1.5 us, mes (k=834) 17 us: crece con k | Si |
| Actualizar / cancelar | O(log n) | ~0.5 us y ~1.4 us por pedido | Si |
| Carga masiva | O(N) heapify + O(N log N) arbol | ~3-7 us por pedido; domina leer y validar el texto | Si |

Efecto del volumen (de 1 000 a 1 000 000 pedidos, 1000 veces mas datos):
- Busqueda: 0.06 -> 0.98 us. Las operaciones por busqueda son constantes (el factor de carga queda
  bajo 0.75), pero con 1 000 000 pedidos (~230 MB) los datos ya no caben en la cache del procesador y
  cada acceso va a la RAM. El crecimiento se debe a la memoria, no al algoritmo: 1000 veces mas datos
  cuestan solo ~16 veces mas, muy lejos de lo que costaria una busqueda lineal.
- Despacho de 100: de 100 000 a 1 000 000 casi no cambia (0.36 -> 0.39 ms): log2 n solo pasa de ~17 a ~20.
  El salto entre 1 000 y 10 000 se debe tambien a la cache: un heap de ~700 elementos cabe completo en ella.
- Rango de 1 mes: k crece 10 veces por fila (77 -> 82 990) y el tiempo crece en proporcion a k (domina el
  termino k de O(log n + k)), mas el mismo efecto de cache.
- Carga: crece algo mas que lineal (4.9 -> 6767 ms), como se espera de N inserciones O(log N) en el arbol
  mas la lectura del archivo.

Las mediciones sueltas varian de una corrida a otra (por ejemplo, la carga de 10 000 dio 21.9 ms en una
tabla y 33.0 ms en la otra, con el mismo archivo). Para el informe conviene correr la opcion 98 2 o 3
veces y usar la corrida mas estable.

## Etapa 7: Benchmark (opcion 98) - compilado con optimizacion (Release -O2)

### Operaciones (pedidos_masivo.csv, promedio de 5 ejecuciones)

| Operacion | Tiempo (ms) | Tiempo (us) |
|---|---:|---:|
| Carga masiva (10000 pedidos) | 21.4227 | 21422.720 |
| Busqueda por ID: primero (PD-000001) | 0.0000 | 0.035 |
| Busqueda por ID: ultimo (PD-010000) | 0.0000 | 0.034 |
| Busqueda por ID: inexistente (PD-999999) | 0.0000 | 0.030 |
| Insercion individual (prom. de 100) | 0.0004 | 0.419 |
| Despacho de 100 urgentes | 0.0577 | 57.740 |
| Consulta ordenada (primeros 30) | 0.0001 | 0.123 |
| Rango: 1 semana (2026-03-02 a 2026-03-08) | 0.0014 | 1.408 |
| Rango: 1 mes (2026-03-01 a 2026-03-31) | 0.0059 | 5.931 |
| Actualizacion de 10 pedidos (Pend->EnTransito) | 0.0025 | 2.520 |
| Eliminacion de 10 pedidos (cancelar) | 0.0097 | 9.720 |

Pedidos en el rango: semana k = 215, mes k = 834.
Busquedas: promedio de 100000 repeticiones; primeros 30: de 1000; rango: de 100.

### Efecto del volumen (archivos generados, promedio de 5 ejecuciones)

| N | Carga (ms) | Busqueda (us) | Despacho 100 (ms) | Rango 1 mes (ms) | k del mes |
|---:|---:|---:|---:|---:|---:|
| 1000 | 6.9990 | 0.0703 | 0.0186 | 0.0005 | 77 |
| 10000 | 23.2669 | 0.1054 | 0.0508 | 0.0064 | 834 |
| 100000 | 256.6006 | 0.2174 | 0.1742 | 0.2382 | 8369 |
| 1000000 | 4909.0636 | 0.5775 | 0.4147 | 12.2038 | 82990 |

Busqueda = promedio de buscar 10000 ids distintos repartidos por el archivo.

### Memoria estimada con sizeof (10000 pedidos)

| Elemento | Bytes c/u | Cantidad | Total (bytes) |
|---|---:|---:|---:|
| Pedido | 160 | 10000 | 1600000 |
| NodoHash | 16 | 10000 | 160000 |
| Celda del arreglo de buckets (NodoHash*) | 8 | 13901 | 111208 |
| NodoRB (incluye TNULL) | 40 | 10001 | 400040 |
| Celda del heap (Pedido*) | 8 | 8192 (capacidad; 7031 usadas) | 65536 |
| **Total** | | | **2336784 (~2.23 MB)** |

Cada Pedido guarda 4 string (32 bytes c/u). Los textos son cortos (<= 15 caracteres), asi que caben dentro del string (optimizacion SSO) y no piden memoria extra. No se cuenta el overhead interno de cada new (~16 bytes por bloque).

