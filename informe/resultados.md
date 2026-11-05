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
