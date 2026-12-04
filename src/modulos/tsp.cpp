#include "modulos/tsp.hpp"

#include <algorithm>
#include <limits>

#include "modulos/dijkstra.hpp"

namespace {

const double INFINITO = std::numeric_limits<double>::infinity();

struct Busqueda {
    const Matriz& matriz;
    std::size_t n;
    std::vector<double> minimos;
    std::vector<bool> visitado;
    std::vector<int> ruta;
    ResultadoTsp mejor{{}, INFINITO, 0, 0};

    void explorar(int actual, double costo, double minimos_restantes) {
        ++mejor.visitadas;
        if (ruta.size() == n) {
            double total = costo + matriz[actual][0];
            if (total < mejor.costo) {
                mejor.costo = total;
                mejor.ruta = ruta;
                mejor.ruta.push_back(0);
            }
            return;
        }
        std::vector<int> candidatos;
        for (std::size_t j = 0; j < n; ++j) {
            if (!visitado[j]) {
                candidatos.push_back(static_cast<int>(j));
            }
        }
        std::stable_sort(candidatos.begin(), candidatos.end(), [&](int a, int b) {
            return matriz[actual][a] < matriz[actual][b];
        });
        for (int j : candidatos) {
            double nuevo = costo + matriz[actual][j];
            double cota = nuevo + minimos_restantes;
            if (cota >= mejor.costo) {
                ++mejor.podadas;
                continue;
            }
            visitado[j] = true;
            ruta.push_back(j);
            explorar(j, nuevo, minimos_restantes - minimos[j]);
            ruta.pop_back();
            visitado[j] = false;
        }
    }
};

}

Matriz matriz_de_distancias(const Grafo& grafo, const std::vector<int>& seleccionados) {
    Matriz matriz;
    for (int origen : seleccionados) {
        ResultadoDijkstra resultado = dijkstra(grafo, origen);
        std::vector<double> fila;
        for (int destino : seleccionados) {
            auto encontrado = resultado.distancia.find(destino);
            fila.push_back(encontrado == resultado.distancia.end() ? INFINITO : encontrado->second);
        }
        matriz.push_back(fila);
    }
    return matriz;
}

ResultadoTsp tsp_ramificacion_poda(const Matriz& matriz) {
    std::size_t n = matriz.size();
    if (n < 2) {
        ResultadoTsp trivial{{}, 0, 0, 0};
        for (std::size_t i = 0; i < n; ++i) {
            trivial.ruta.push_back(static_cast<int>(i));
        }
        return trivial;
    }
    Busqueda busqueda{matriz, n, {}, std::vector<bool>(n, false), {0}};
    for (std::size_t i = 0; i < n; ++i) {
        double menor = INFINITO;
        for (std::size_t j = 0; j < n; ++j) {
            if (j != i) {
                menor = std::min(menor, matriz[i][j]);
            }
        }
        busqueda.minimos.push_back(menor);
    }
    busqueda.visitado[0] = true;
    double restantes = 0;
    for (std::size_t i = 1; i < n; ++i) {
        restantes += busqueda.minimos[i];
    }
    busqueda.explorar(0, 0, restantes);
    return busqueda.mejor;
}
