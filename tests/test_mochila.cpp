#include "modulos/mochila.hpp"
#include "prueba.hpp"

PRUEBA("mochila: valor maximo sin pasarse del peso") {
    std::vector<Suministro> objetos = {{"a", 1, 1}, {"b", 3, 4}, {"c", 4, 5}, {"d", 5, 7}};
    ResultadoMochila resultado = mochila(7, objetos);
    VERIFICAR(resultado.valor == 9);
    int peso = 0;
    int valor = 0;
    for (const Suministro& s : resultado.elegidos) {
        peso += s.peso;
        valor += s.valor;
    }
    VERIFICAR(valor == 9);
    VERIFICAR(peso <= 7);
}

PRUEBA("mochila: capacidad cero") {
    VERIFICAR(mochila(0, {{"a", 1, 5}}).valor == 0);
}
