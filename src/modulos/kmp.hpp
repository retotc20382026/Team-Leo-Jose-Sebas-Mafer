#pragma once

#include <cstddef>
#include <string>
#include <vector>

std::vector<std::size_t> tabla_fallo(const std::string& patron);
std::vector<std::size_t> buscar_kmp(const std::string& texto, const std::string& patron);
