#include "lugares.hpp"

#include <algorithm>
#include <cctype>

Lugares::Lugares(const std::vector<Lugar>& lista) {
    for (const Lugar& lugar : lista) {
        if (nombres.count(lugar.id) > 0) {
            continue;
        }
        nombres[lugar.id] = lugar.nombre;
        por_nombre.insert({lugar.nombre, lugar.id});
        normalizados.push_back({normalizar(lugar.nombre), lugar.id});
        ordenados.push_back(lugar.id);
        arbol.insertar(lugar.nombre);
    }
    std::sort(ordenados.begin(), ordenados.end());
}

bool Lugares::existe(int id) const {
    return nombres.count(id) > 0;
}

std::string Lugares::nombre(int id) const {
    auto encontrado = nombres.find(id);
    return encontrado == nombres.end() ? std::to_string(id) : encontrado->second;
}

std::string Lugares::etiqueta(int id) const {
    return nombre(id) + " (" + std::to_string(id) + ")";
}

std::vector<int> Lugares::buscar(const std::string& texto, std::size_t limite) const {
    std::string clave = normalizar(texto);
    if (clave.empty()) {
        return {};
    }
    if (std::all_of(clave.begin(), clave.end(), [](unsigned char c) { return std::isdigit(c) != 0; })) {
        if (clave.size() > 9) {
            return {};
        }
        int id = std::stoi(clave);
        return existe(id) ? std::vector<int>{id} : std::vector<int>{};
    }
    std::vector<int> encontrados;
    for (const std::string& completo : arbol.buscar_prefijo(clave, limite)) {
        auto it = por_nombre.find(completo);
        if (it == por_nombre.end()) {
            continue;
        }
        if (normalizar(completo) == clave) {
            return {it->second};
        }
        encontrados.push_back(it->second);
    }
    if (!encontrados.empty()) {
        return encontrados;
    }
    for (const auto& [nombre_normalizado, id] : normalizados) {
        if (nombre_normalizado.find(clave) != std::string::npos) {
            encontrados.push_back(id);
            if (encontrados.size() >= limite) {
                break;
            }
        }
    }
    return encontrados;
}

const std::vector<int>& Lugares::ids() const {
    return ordenados;
}

const Trie& Lugares::trie() const {
    return arbol;
}
