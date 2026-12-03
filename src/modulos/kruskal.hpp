#pragma once

#include <unordered_map>
#include <vector>

#include "tipos.hpp"

class UnionFind {
public:
    explicit UnionFind(const std::vector<int>& elementos);
    int encontrar(int x);
    bool unir(int a, int b);

private:
    std::unordered_map<int, int> padre;
    std::unordered_map<int, int> rango;
};

struct ResultadoKruskal {
    std::vector<Calle> elegidas;
    double total;
};

ResultadoKruskal kruskal(const std::vector<int>& nodos, const std::vector<Calle>& calles);
