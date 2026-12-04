#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

std::string normalizar(const std::string& texto);

class Trie {
public:
    Trie();
    void insertar(const std::string& nombre);
    std::vector<std::string> buscar_prefijo(const std::string& prefijo, std::size_t limite = 5) const;
    std::size_t total() const;

private:
    struct Nodo {
        std::map<unsigned char, int> hijos;
        int nombre = -1;
    };
    std::vector<Nodo> nodos;
    std::vector<std::string> nombres;
};
