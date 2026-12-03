#include "modulos/flujo.hpp"
#include "prueba.hpp"

PRUEBA("flujo: caso clasico y sus cuellos de botella") {
    std::vector<Capacidad> capacidades = {{1, 2, 3}, {1, 3, 2}, {2, 3, 1}, {2, 4, 2}, {3, 4, 3}};
    ResultadoFlujo resultado = flujo_maximo(capacidades, 1, 4);
    VERIFICAR(resultado.flujo == 5);
    long long suma = 0;
    for (const Capacidad& c : resultado.cuellos) {
        suma += c.autos_hora;
    }
    VERIFICAR(suma == 5);
}

PRUEBA("flujo: sin camino entre fuente y sumidero") {
    VERIFICAR(flujo_maximo({{1, 2, 5}, {3, 4, 5}}, 1, 4).flujo == 0);
}
