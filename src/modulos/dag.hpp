#pragma once

#include <optional>
#include <vector>

#include "tipos.hpp"

struct ResultadoDag {
    std::vector<int> orden;
    std::vector<int> camino;
    double duracion;
};

std::optional<std::vector<int>> orden_topologico(const std::vector<Obra>& obras);
std::optional<ResultadoDag> camino_critico(const std::vector<Obra>& obras);
