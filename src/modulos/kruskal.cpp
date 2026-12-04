#include "modulos/kruskal.hpp"

#include <algorithm>
#include <numeric>

UnionFind::UnionFind(const std::vector<int>& elementos) {
    padre.reserve(elementos.size());
    rango.reserve(elementos.size());
    for (int e : elementos) {
        padre[e] = e;
        rango[e] = 0;
    }
}

int UnionFind::encontrar(int x) {
    if (padre.find(x) == padre.end()) {
        padre[x] = x;
        rango[x] = 0;
    }
    int raiz = x;
    while (padre[raiz] != raiz) {
        raiz = padre[raiz];
    }
    while (padre[x] != raiz) {
        int siguiente = padre[x];
        padre[x] = raiz;
        x = siguiente;
    }
    return raiz;
}

bool UnionFind::unir(int a, int b) {
    int ra = encontrar(a);
    int rb = encontrar(b);
    if (ra == rb) {
        return false;
    }
    if (rango[ra] < rango[rb]) {
        std::swap(ra, rb);
    }
    padre[rb] = ra;
    if (rango[ra] == rango[rb]) {
        ++rango[ra];
    }
    return true;
}

ResultadoKruskal kruskal(const std::vector<int>& nodos, const std::vector<Calle>& calles) {
    std::vector<std::size_t> orden(calles.size());
    std::iota(orden.begin(), orden.end(), 0);
    std::stable_sort(orden.begin(), orden.end(), [&](std::size_t a, std::size_t b) {
        return calles[a].distancia < calles[b].distancia;
    });
    UnionFind conjuntos(nodos);
    ResultadoKruskal resultado{{}, 0};
    for (std::size_t i : orden) {
        const Calle& calle = calles[i];
        if (conjuntos.unir(calle.origen, calle.destino)) {
            resultado.elegidas.push_back(calle);
            resultado.total += calle.distancia;
            if (resultado.elegidas.size() + 1 == nodos.size()) {
                break;
            }
        }
    }
    return resultado;
}
