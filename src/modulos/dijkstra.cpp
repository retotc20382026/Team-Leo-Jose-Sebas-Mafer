#include "modulos/dijkstra.hpp"

#include <algorithm>
#include <unordered_set>

#include "modulos/heap.hpp"

ResultadoDijkstra dijkstra(const Grafo& grafo, int origen, std::optional<int> destino) {
    ResultadoDijkstra resultado;
    resultado.distancia[origen] = 0;
    std::unordered_set<int> visitados;
    MinHeap cola;
    cola.insertar(0, origen);
    while (!cola.vacio()) {
        auto [costo, u] = cola.extraer();
        if (!visitados.insert(u).second) {
            continue;
        }
        if (destino && u == *destino) {
            break;
        }
        auto vecinos = grafo.find(u);
        if (vecinos == grafo.end()) {
            continue;
        }
        for (const auto& [v, peso] : vecinos->second) {
            double nuevo = costo + peso;
            auto actual = resultado.distancia.find(v);
            if (actual == resultado.distancia.end() || nuevo < actual->second) {
                resultado.distancia[v] = nuevo;
                resultado.previo[v] = u;
                cola.insertar(nuevo, v);
            }
        }
    }
    return resultado;
}

std::vector<int> reconstruir_camino(const ResultadoDijkstra& resultado, int origen, int destino) {
    if (resultado.distancia.find(destino) == resultado.distancia.end()) {
        return {};
    }
    std::vector<int> camino = {destino};
    while (camino.back() != origen) {
        camino.push_back(resultado.previo.at(camino.back()));
    }
    std::reverse(camino.begin(), camino.end());
    return camino;
}
