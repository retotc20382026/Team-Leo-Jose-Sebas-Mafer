#include "lugares.hpp"
#include "prueba.hpp"

namespace {

Lugares lugares_de_ejemplo() {
    return Lugares({{1, 0, 0, "Palacio de Gobierno"},
                    {8, 0, 0, "Parque Metropolitano"},
                    {9, 0, 0, "Estación de Bomberos Sur"},
                    {14, 0, 0, "Cruz Roja"}});
}

}

PRUEBA("lugares: busca por numero o por nombre completo") {
    Lugares lugares = lugares_de_ejemplo();
    VERIFICAR(lugares.buscar("14") == std::vector<int>{14});
    VERIFICAR(lugares.buscar("cruz roja") == std::vector<int>{14});
    VERIFICAR(lugares.buscar("999").empty());
}

PRUEBA("lugares: busca por inicio o por parte del nombre") {
    Lugares lugares = lugares_de_ejemplo();
    std::vector<int> esperado = {1, 8};
    VERIFICAR(lugares.buscar("pa") == esperado);
    VERIFICAR(lugares.buscar("bomberos") == std::vector<int>{9});
    VERIFICAR(lugares.buscar("xyz").empty());
    VERIFICAR(lugares.etiqueta(9) == "Estación de Bomberos Sur (9)");
}
