#pragma once

#include <vector>

#include "tipos.hpp"

struct ResultadoMochila {
    long long valor;
    std::vector<Suministro> elegidos;
};

ResultadoMochila mochila(int capacidad, const std::vector<Suministro>& suministros);
