#pragma once

#include <cstddef>
#include <utility>
#include <vector>

class MinHeap {
public:
    void insertar(double prioridad, int valor);
    std::pair<double, int> extraer();
    std::size_t tamano() const;
    bool vacio() const;

private:
    std::vector<std::pair<double, int>> datos;
};
