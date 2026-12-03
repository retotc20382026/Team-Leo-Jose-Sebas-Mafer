#include "modulos/heap.hpp"

#include <stdexcept>

void MinHeap::insertar(double prioridad, int valor) {
    datos.push_back({prioridad, valor});
    std::size_t i = datos.size() - 1;
    while (i > 0) {
        std::size_t padre = (i - 1) / 2;
        if (datos[padre].first <= datos[i].first) {
            break;
        }
        std::swap(datos[padre], datos[i]);
        i = padre;
    }
}

std::pair<double, int> MinHeap::extraer() {
    if (datos.empty()) {
        throw std::out_of_range("el heap esta vacio");
    }
    std::pair<double, int> minimo = datos[0];
    datos[0] = datos.back();
    datos.pop_back();
    std::size_t i = 0;
    std::size_t n = datos.size();
    while (true) {
        std::size_t izquierdo = 2 * i + 1;
        std::size_t derecho = 2 * i + 2;
        std::size_t menor = i;
        if (izquierdo < n && datos[izquierdo].first < datos[menor].first) {
            menor = izquierdo;
        }
        if (derecho < n && datos[derecho].first < datos[menor].first) {
            menor = derecho;
        }
        if (menor == i) {
            break;
        }
        std::swap(datos[i], datos[menor]);
        i = menor;
    }
    return minimo;
}

std::size_t MinHeap::tamano() const {
    return datos.size();
}

bool MinHeap::vacio() const {
    return datos.empty();
}
