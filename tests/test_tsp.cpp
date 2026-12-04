#include "modulos/tsp.hpp"
#include "prueba.hpp"

PRUEBA("tsp: ciclo optimo en un cuadrado") {
    Matriz matriz = {
        {0, 1, 2, 1},
        {1, 0, 1, 2},
        {2, 1, 0, 1},
        {1, 2, 1, 0},
    };
    ResultadoTsp resultado = tsp_ramificacion_poda(matriz);
    VERIFICAR(resultado.costo == 4);
    VERIFICAR(resultado.ruta.front() == resultado.ruta.back());
    VERIFICAR(resultado.ruta.size() == 5);
}
