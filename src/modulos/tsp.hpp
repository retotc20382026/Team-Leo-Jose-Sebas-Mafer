#pragma once

#include <vector>

#include "tipos.hpp"

using Matriz = std::vector<std::vector<double>>;

struct ResultadoTsp {
    std::vector<int> ruta;
    double costo;
    long long podadas;
    long long visitadas;
};

Matriz matriz_de_distancias(const Grafo& grafo, const std::vector<int>& seleccionados);
ResultadoTsp tsp_ramificacion_poda(const Matriz& matriz);
