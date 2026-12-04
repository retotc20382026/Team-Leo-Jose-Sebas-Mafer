#include "modulos/trie.hpp"

#include <cctype>

namespace {

char sin_acento(unsigned char segundo) {
    if ((segundo >= 0x80 && segundo <= 0x85) || (segundo >= 0xA0 && segundo <= 0xA5)) {
        return 'a';
    }
    if ((segundo >= 0x88 && segundo <= 0x8B) || (segundo >= 0xA8 && segundo <= 0xAB)) {
        return 'e';
    }
    if ((segundo >= 0x8C && segundo <= 0x8F) || (segundo >= 0xAC && segundo <= 0xAF)) {
        return 'i';
    }
    if ((segundo >= 0x92 && segundo <= 0x96) || (segundo >= 0xB2 && segundo <= 0xB6)) {
        return 'o';
    }
    if ((segundo >= 0x99 && segundo <= 0x9C) || (segundo >= 0xB9 && segundo <= 0xBC)) {
        return 'u';
    }
    if (segundo == 0x91 || segundo == 0xB1) {
        return 'n';
    }
    if (segundo == 0x87 || segundo == 0xA7) {
        return 'c';
    }
    if (segundo == 0x9D || segundo == 0xBD || segundo == 0xBF) {
        return 'y';
    }
    return 0;
}

}

std::string normalizar(const std::string& texto) {
    std::string resultado;
    for (std::size_t i = 0; i < texto.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(texto[i]);
        if (c == 0xC3 && i + 1 < texto.size()) {
            char letra = sin_acento(static_cast<unsigned char>(texto[i + 1]));
            if (letra != 0) {
                resultado += letra;
                ++i;
                continue;
            }
        }
        resultado += c < 128 ? static_cast<char>(std::tolower(c)) : static_cast<char>(c);
    }
    std::size_t inicio = resultado.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) {
        return "";
    }
    std::size_t fin = resultado.find_last_not_of(" \t\r\n");
    return resultado.substr(inicio, fin - inicio + 1);
}

Trie::Trie() : nodos(1) {}

void Trie::insertar(const std::string& nombre) {
    int actual = 0;
    for (char letra : normalizar(nombre)) {
        unsigned char clave = static_cast<unsigned char>(letra);
        auto encontrado = nodos[actual].hijos.find(clave);
        if (encontrado == nodos[actual].hijos.end()) {
            int nuevo = static_cast<int>(nodos.size());
            nodos[actual].hijos[clave] = nuevo;
            nodos.emplace_back();
            actual = nuevo;
        } else {
            actual = encontrado->second;
        }
    }
    if (nodos[actual].nombre == -1) {
        nodos[actual].nombre = static_cast<int>(nombres.size());
        nombres.push_back(nombre);
    } else {
        nombres[nodos[actual].nombre] = nombre;
    }
}

std::vector<std::string> Trie::buscar_prefijo(const std::string& prefijo, std::size_t limite) const {
    int actual = 0;
    for (char letra : normalizar(prefijo)) {
        auto encontrado = nodos[actual].hijos.find(static_cast<unsigned char>(letra));
        if (encontrado == nodos[actual].hijos.end()) {
            return {};
        }
        actual = encontrado->second;
    }
    std::vector<std::string> resultados;
    std::vector<int> pila = {actual};
    while (!pila.empty() && resultados.size() < limite) {
        int nodo = pila.back();
        pila.pop_back();
        if (nodos[nodo].nombre != -1) {
            resultados.push_back(nombres[nodos[nodo].nombre]);
        }
        for (auto it = nodos[nodo].hijos.rbegin(); it != nodos[nodo].hijos.rend(); ++it) {
            pila.push_back(it->second);
        }
    }
    return resultados;
}

std::size_t Trie::total() const {
    return nombres.size();
}
