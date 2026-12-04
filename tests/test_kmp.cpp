#include "modulos/kmp.hpp"
#include "prueba.hpp"

PRUEBA("kmp: varias apariciones") {
    std::vector<std::size_t> esperado = {0, 7};
    VERIFICAR(buscar_kmp("RRVARVVRRVAR", "RRVAR") == esperado);
}

PRUEBA("kmp: coincidencias traslapadas") {
    std::vector<std::size_t> esperado = {0, 1, 2};
    VERIFICAR(buscar_kmp("AAAA", "AA") == esperado);
}

PRUEBA("kmp: patron que no existe") {
    VERIFICAR(buscar_kmp("VVVV", "RB").empty());
}

PRUEBA("kmp: patron vacio") {
    VERIFICAR(buscar_kmp("VVV", "").empty());
}
