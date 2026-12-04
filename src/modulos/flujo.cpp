#include "modulos/flujo.hpp"

#include <algorithm>
#include <deque>
#include <limits>
#include <unordered_map>

namespace {

struct Arista {
    int destino;
    long long capacidad;
};

struct Residual {
    std::unordered_map<int, int> indice;
    std::vector<std::vector<int>> salidas;
    std::vector<Arista> aristas;

    int nodo(int id) {
        auto encontrado = indice.find(id);
        if (encontrado != indice.end()) {
            return encontrado->second;
        }
        int nuevo = static_cast<int>(salidas.size());
        indice[id] = nuevo;
        salidas.emplace_back();
        return nuevo;
    }

    void agregar(int origen, int destino, long long capacidad) {
        salidas[origen].push_back(static_cast<int>(aristas.size()));
        aristas.push_back({destino, capacidad});
        salidas[destino].push_back(static_cast<int>(aristas.size()));
        aristas.push_back({origen, 0});
    }
};

std::vector<int> buscar_aumentante(const Residual& red, int fuente, int sumidero) {
    std::vector<int> llegada(red.salidas.size(), -1);
    std::vector<bool> visto(red.salidas.size(), false);
    visto[fuente] = true;
    std::deque<int> cola = {fuente};
    while (!cola.empty()) {
        int u = cola.front();
        cola.pop_front();
        for (int a : red.salidas[u]) {
            int v = red.aristas[a].destino;
            if (red.aristas[a].capacidad > 0 && !visto[v]) {
                visto[v] = true;
                llegada[v] = a;
                if (v == sumidero) {
                    return llegada;
                }
                cola.push_back(v);
            }
        }
    }
    return {};
}

std::vector<bool> alcanzables(const Residual& red, int fuente) {
    std::vector<bool> visto(red.salidas.size(), false);
    visto[fuente] = true;
    std::deque<int> cola = {fuente};
    while (!cola.empty()) {
        int u = cola.front();
        cola.pop_front();
        for (int a : red.salidas[u]) {
            int v = red.aristas[a].destino;
            if (red.aristas[a].capacidad > 0 && !visto[v]) {
                visto[v] = true;
                cola.push_back(v);
            }
        }
    }
    return visto;
}

}

ResultadoFlujo flujo_maximo(const std::vector<Capacidad>& capacidades, int fuente, int sumidero) {
    Residual red;
    for (const Capacidad& c : capacidades) {
        int origen = red.nodo(c.origen);
        int destino = red.nodo(c.destino);
        red.agregar(origen, destino, c.autos_hora);
    }
    ResultadoFlujo resultado{0, {}};
    auto f = red.indice.find(fuente);
    auto s = red.indice.find(sumidero);
    if (f == red.indice.end() || s == red.indice.end() || fuente == sumidero) {
        return resultado;
    }
    int origen = f->second;
    int destino = s->second;
    while (true) {
        std::vector<int> llegada = buscar_aumentante(red, origen, destino);
        if (llegada.empty()) {
            break;
        }
        long long cuello = std::numeric_limits<long long>::max();
        for (int v = destino; v != origen; v = red.aristas[llegada[v] ^ 1].destino) {
            cuello = std::min(cuello, red.aristas[llegada[v]].capacidad);
        }
        for (int v = destino; v != origen; v = red.aristas[llegada[v] ^ 1].destino) {
            red.aristas[llegada[v]].capacidad -= cuello;
            red.aristas[llegada[v] ^ 1].capacidad += cuello;
        }
        resultado.flujo += cuello;
    }
    std::vector<bool> lado_fuente = alcanzables(red, origen);
    for (const Capacidad& c : capacidades) {
        if (lado_fuente[red.indice[c.origen]] && !lado_fuente[red.indice[c.destino]]) {
            resultado.cuellos.push_back(c);
        }
    }
    return resultado;
}
