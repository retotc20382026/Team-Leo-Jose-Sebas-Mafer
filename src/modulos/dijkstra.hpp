#pragma once

#include <optional>
#include <unordered_map>
#include <vector>

#include "tipos.hpp"

struct ResultadoDijkstra {
    std::unordered_map<int, double> distancia;
    std::unordered_map<int, int> previo;
};

ResultadoDijkstra dijkstra(const Grafo& grafo, int origen, std::optional<int> destino = std::nullopt);
std::vector<int> reconstruir_camino(const ResultadoDijkstra& resultado, int origen, int destino);
