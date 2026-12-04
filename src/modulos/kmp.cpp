#include "modulos/kmp.hpp"

std::vector<std::size_t> tabla_fallo(const std::string& patron) {
    std::vector<std::size_t> tabla(patron.size(), 0);
    std::size_t k = 0;
    for (std::size_t i = 1; i < patron.size(); ++i) {
        while (k > 0 && patron[i] != patron[k]) {
            k = tabla[k - 1];
        }
        if (patron[i] == patron[k]) {
            ++k;
        }
        tabla[i] = k;
    }
    return tabla;
}

std::vector<std::size_t> buscar_kmp(const std::string& texto, const std::string& patron) {
    std::vector<std::size_t> posiciones;
    if (patron.empty() || patron.size() > texto.size()) {
        return posiciones;
    }
    std::vector<std::size_t> tabla = tabla_fallo(patron);
    std::size_t k = 0;
    std::size_t m = patron.size();
    for (std::size_t i = 0; i < texto.size(); ++i) {
        while (k > 0 && texto[i] != patron[k]) {
            k = tabla[k - 1];
        }
        if (texto[i] == patron[k]) {
            ++k;
        }
        if (k == m) {
            posiciones.push_back(i + 1 - m);
            k = tabla[k - 1];
        }
    }
    return posiciones;
}
