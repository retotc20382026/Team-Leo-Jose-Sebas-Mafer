# Urban OS

Motor algorítmico para una Smart City. Programa de consola en C++17, sin librerías externas: los 8 algoritmos están escritos desde cero.

## Módulos elegidos

| Módulo | Algoritmos | Complejidad |
|---|---|---|
| 1. Tráfico y búsqueda | Trie, KMP | Trie: O(L) por búsqueda. KMP: O(N + M) |
| 2. Ruteo de emergencias | Dijkstra con Min-Heap propio, camino crítico en DAG | Dijkstra: O(E log V). DAG: O(V + E) |
| 3. Infraestructura y evacuación | Kruskal con Union-Find, Edmonds-Karp | Kruskal: O(E log E). Edmonds-Karp: O(V E²) |
| 4. Logística operativa | Mochila 0/1 (DP), Agente Viajero con ramificación y poda | Mochila: O(N W). TSP: O(N!) en el peor caso, la poda lo recorta |

## Compilar y correr

Necesitas `g++` con C++17 y `make`. En Windows, usa la terminal de Ubuntu (WSL) en VS Code; si te faltan: `sudo apt install g++ make`.

    make
    ./urban_os

Sin `make` (por ejemplo MinGW en Windows):

    g++ -std=c++17 -O2 -Isrc -o urban_os src/*.cpp src/modulos/*.cpp
    ./urban_os

Otras formas de abrirlo:

    ./urban_os otra_carpeta     usa otra carpeta de datos
    ./urban_os --demo           corre los 8 algoritmos y termina
    ./urban_os --ayuda          muestra cómo se usa

## Cómo usarlo

1. Al abrir, el programa carga la carpeta `datos/` y muestra un menú agrupado por módulo.
2. Escribe el número de la opción y Enter.
3. Cada pregunta trae un valor entre `[corchetes]`. Si solo das Enter, se usa ese valor.
4. Para elegir un lugar puedes escribir su número (`9`) o parte de su nombre (`bomberos`). Si hay varios parecidos, te muestra una lista para elegir. `L` muestra todos los lugares.
5. Cada resultado dice cuánto tardó el algoritmo y se guarda en `salida/resultados.txt` y `salida/tiempos.csv`.
6. `9` corre los 8 algoritmos seguidos, `A` abre la ayuda y `0` sale.

Ejemplo, ruta de ambulancia del Hospital General a la Estación de Bomberos Sur:

    Elige una opcion: 3
    Origen (numero o nombre) [Palacio de Gobierno (1)]: hospital
        -> Hospital General (7)
    Destino (numero o nombre) [Museo de Bellas Artes (15)]: bomberos
        -> Estación de Bomberos Sur (9)

    -- Ruta de emergencia (Dijkstra) ------------------------
    Distancia total     3,750 m
    Paradas             6

## Datos

La carpeta de datos debe tener `nodos.csv` y `calles.csv`, o un `sample_data.json`. Opcionales: `capacidades.csv`, `obras.csv`, `suministros.csv` y `traffic_logs.txt` (si no está, se usa `traffic_sample.txt`). Nada está escrito dentro del código.

## Pruebas

    make pruebas

GitHub Actions corre las mismas pruebas en cada Pull Request hacia `main`.

## Pruebas de estrés

    make generar_stress
    ./generar_stress 300 10000000
    ./urban_os datos_stress --demo

Genera 90,000 lugares, 179,400 calles y un registro de 10 millones de letras en `datos_stress/` (ignorada por Git).

## Flujo de datos (EPS)

```mermaid
flowchart LR
    A[CSV / JSON / TXT] --> B[cargador.cpp]
    B --> C[Grafo, calles, obras, suministros, registro]
    C --> D[main.cpp: menu]
    D --> E[src/modulos]
    E --> F[Resultado + tiempo]
    F --> G[Pantalla]
    F --> H[salida/resultados.txt y tiempos.csv]
```

## Estructura

    src/main.cpp            menú y orquestación
    src/interfaz.cpp        colores, preguntas y formato
    src/lugares.cpp         buscar lugares por número o nombre (usa el Trie)
    src/cargador.cpp        lectura de CSV y JSON
    src/salida.cpp          exportación de resultados y tiempos
    src/modulos/            los 8 algoritmos y el Min-Heap
    tests/                  pruebas unitarias
    herramientas/           generador de datos de estrés
    datos/                  datos de muestra
