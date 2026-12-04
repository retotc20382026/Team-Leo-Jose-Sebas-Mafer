#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "modulos/trie.hpp"
#include "tipos.hpp"

class Lugares {
public:
    explicit Lugares(const std::vector<Lugar>& lista);
    bool existe(int id) const;
    std::string nombre(int id) const;
    std::string etiqueta(int id) const;
    std::vector<int> buscar(const std::string& texto, std::size_t limite = 8) const;
    const std::vector<int>& ids() const;
    const Trie& trie() const;

private:
    std::unordered_map<int, std::string> nombres;
    std::unordered_map<std::string, int> por_nombre;
    std::vector<std::pair<std::string, int>> normalizados;
    std::vector<int> ordenados;
    Trie arbol;
};
