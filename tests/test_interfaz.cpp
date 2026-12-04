#include "interfaz.hpp"
#include "prueba.hpp"

PRUEBA("interfaz: lee listas con comas y rangos") {
    auto lista = ui::leer_lista("1-3, 7,9");
    VERIFICAR(lista.has_value());
    std::vector<int> esperado = {1, 2, 3, 7, 9};
    VERIFICAR(*lista == esperado);
    VERIFICAR(ui::compactar_lista({1, 2, 3, 4, 7, 9, 10}) == "1-4,7,9,10");
}

PRUEBA("interfaz: rechaza listas mal escritas y formatea numeros") {
    VERIFICAR(!ui::leer_lista("1-a").has_value());
    VERIFICAR(!ui::leer_lista("5-2").has_value());
    VERIFICAR(ui::miles(11550) == "11,550");
    VERIFICAR(ui::miles(2800.5) == "2,800.5");
}
