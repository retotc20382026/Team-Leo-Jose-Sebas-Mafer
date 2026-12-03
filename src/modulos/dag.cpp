#include "modulos/dag.hpp"

#include <algorithm>
#include <deque>
#include <unordered_map>
#include <utility>

namespace {

struct Dag {
    std::vector<int> nodos;
    std::unordered_map<int, int> posicion;
    std::vector<std::vector<std::pair<int, double>>> adyacentes;
    std::vector<int> entradas;

    int indice(int id) {
        auto encontrado = posicion.find(id);
        if (encontrado != posicion.end()) {
            return encontrado->second;
        }
        int nuevo = static_cast<int>(nodos.size());
        posicion[id] = nuevo;
        nodos.push_back(id);
        adyacentes.emplace_back();
        entradas.push_back(0);
        return nuevo;
    }
};

Dag armar_dag(const std::vector<Obra>& obras) {
    Dag dag;
    for (const Obra& obra : obras) {
        int origen = dag.indice(obra.origen);
        int destino = dag.indice(obra.destino);
        dag.adyacentes[origen].push_back({destino, obra.dias});
        ++dag.entradas[destino];
    }
    return dag;
}

std::optional<std::vector<int>> orden_por_indices(Dag& dag) {
    std::deque<int> cola;
    for (std::size_t i = 0; i < dag.nodos.size(); ++i) {
        if (dag.entradas[i] == 0) {
            cola.push_back(static_cast<int>(i));
        }
    }
    std::vector<int> orden;
    while (!cola.empty()) {
        int u = cola.front();
        cola.pop_front();
        orden.push_back(u);
        for (const auto& [v, dias] : dag.adyacentes[u]) {
            (void)dias;
            if (--dag.entradas[v] == 0) {
                cola.push_back(v);
            }
        }
    }
    if (orden.size() != dag.nodos.size()) {
        return std::nullopt;
    }
    return orden;
}

}

std::optional<std::vector<int>> orden_topologico(const std::vector<Obra>& obras) {
    Dag dag = armar_dag(obras);
    auto orden = orden_por_indices(dag);
    if (!orden) {
        return std::nullopt;
    }
    std::vector<int> ids;
    for (int i : *orden) {
        ids.push_back(dag.nodos[i]);
    }
    return ids;
}

std::optional<ResultadoDag> camino_critico(const std::vector<Obra>& obras) {
    Dag dag = armar_dag(obras);
    auto orden = orden_por_indices(dag);
    if (!orden) {
        return std::nullopt;
    }
    ResultadoDag resultado{{}, {}, 0};
    if (orden->empty()) {
        return resultado;
    }
    std::vector<double> distancia(dag.nodos.size(), 0);
    std::vector<int> previo(dag.nodos.size(), -1);
    for (int u : *orden) {
        resultado.orden.push_back(dag.nodos[u]);
        for (const auto& [v, dias] : dag.adyacentes[u]) {
            if (distancia[u] + dias > distancia[v]) {
                distancia[v] = distancia[u] + dias;
                previo[v] = u;
            }
        }
    }
    int fin = (*orden)[0];
    for (int u : *orden) {
        if (distancia[u] > distancia[fin]) {
            fin = u;
        }
    }
    for (int actual = fin; actual != -1; actual = previo[actual]) {
        resultado.camino.push_back(dag.nodos[actual]);
    }
    std::reverse(resultado.camino.begin(), resultado.camino.end());
    resultado.duracion = distancia[fin];
    return resultado;
}
