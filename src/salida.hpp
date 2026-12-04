#pragma once

#include <string>
#include <vector>

void guardar_resultado(const std::string& titulo, const std::vector<std::string>& lineas);
void guardar_tiempo(const std::string& modulo, const std::string& algoritmo, long long tamano, double milisegundos);
