#pragma once

#include <vector>

#include "tipos.hpp"

struct ResultadoFlujo {
    long long flujo;
    std::vector<Capacidad> cuellos;
};

ResultadoFlujo flujo_maximo(const std::vector<Capacidad>& capacidades, int fuente, int sumidero);
