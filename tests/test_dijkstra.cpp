#include "cargador.hpp"
#include "modulos/dijkstra.hpp"
#include "modulos/heap.hpp"
#include "prueba.hpp"

namespace {

Grafo grafo_de_ejemplo() {
    std::vector<Calle> calles = {{1, 2, 1, false}, {2, 3, 2, false}, {1, 3, 10, false}, {3, 4, 1, true}};
    return construir_grafo({1, 2, 3, 4}, calles);
}

}

PRUEBA("heap: saca siempre el menor") {
    MinHeap heap;
    for (int x : {5, 3, 8, 1, 9, 2}) {
        heap.insertar(x, x);
    }
    std::vector<double> salida;
    while (!heap.vacio()) {
        salida.push_back(heap.extraer().first);
    }
    std::vector<double> esperado = {1, 2, 3, 5, 8, 9};
    VERIFICAR(salida == esperado);
}

PRUEBA("dijkstra: camino mas corto") {
    ResultadoDijkstra resultado = dijkstra(grafo_de_ejemplo(), 1, 4);
    std::vector<int> esperado = {1, 2, 3, 4};
    VERIFICAR(reconstruir_camino(resultado, 1, 4) == esperado);
    VERIFICAR(resultado.distancia.at(4) == 4);
}

PRUEBA("dijkstra: respeta las calles de un sentido") {
    ResultadoDijkstra resultado = dijkstra(grafo_de_ejemplo(), 4, 1);
    VERIFICAR(reconstruir_camino(resultado, 4, 1).empty());
}
