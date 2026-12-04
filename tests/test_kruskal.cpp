#include "modulos/kruskal.hpp"
#include "prueba.hpp"

PRUEBA("kruskal: arbol de expansion minima") {
    std::vector<Calle> calles = {{1, 2, 1, false}, {2, 3, 2, false}, {1, 3, 3, false}, {3, 4, 4, false}};
    ResultadoKruskal resultado = kruskal({1, 2, 3, 4}, calles);
    VERIFICAR(resultado.total == 7);
    VERIFICAR(resultado.elegidas.size() == 3);
}

PRUEBA("kruskal: union-find une y detecta grupos") {
    UnionFind grupos({1, 2, 3});
    VERIFICAR(grupos.unir(1, 2));
    VERIFICAR(!grupos.unir(2, 1));
    VERIFICAR(grupos.encontrar(1) == grupos.encontrar(2));
}
