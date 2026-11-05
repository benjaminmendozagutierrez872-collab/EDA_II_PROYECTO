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
