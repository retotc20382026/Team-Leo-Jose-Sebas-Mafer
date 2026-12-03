#include "modulos/dag.hpp"
#include "prueba.hpp"

PRUEBA("dag: camino critico") {
    std::vector<Obra> obras = {{1, 2, 5}, {1, 3, 3}, {2, 4, 6}, {3, 4, 2}};
    auto resultado = camino_critico(obras);
    VERIFICAR(resultado.has_value());
    std::vector<int> esperado = {1, 2, 4};
    VERIFICAR(resultado->camino == esperado);
    VERIFICAR(resultado->duracion == 11);
}

PRUEBA("dag: detecta ciclos") {
    VERIFICAR(!orden_topologico({{1, 2, 1}, {2, 1, 1}}).has_value());
}
