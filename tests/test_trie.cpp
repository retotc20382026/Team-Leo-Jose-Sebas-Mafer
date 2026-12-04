#include "modulos/trie.hpp"
#include "prueba.hpp"

namespace {

Trie trie_de_ejemplo() {
    Trie trie;
    for (const char* nombre : {"Zaragoza", "Zacatecas", "Zarco", "Juarez", "Álvaro Obregón"}) {
        trie.insertar(nombre);
    }
    return trie;
}

}

PRUEBA("trie: encuentra por prefijo") {
    std::vector<std::string> esperado = {"Zaragoza", "Zarco"};
    VERIFICAR(trie_de_ejemplo().buscar_prefijo("Zar") == esperado);
}

PRUEBA("trie: respeta el limite") {
    VERIFICAR(trie_de_ejemplo().buscar_prefijo("Za", 2).size() == 2);
}

PRUEBA("trie: sin resultados") {
    VERIFICAR(trie_de_ejemplo().buscar_prefijo("Xyz").empty());
}

PRUEBA("trie: ignora acentos y mayusculas") {
    std::vector<std::string> esperado = {"Álvaro Obregón"};
    VERIFICAR(trie_de_ejemplo().buscar_prefijo("alvaro") == esperado);
}
