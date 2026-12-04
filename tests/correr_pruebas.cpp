#include <exception>
#include <iostream>

#include "prueba.hpp"

int main() {
    int fallas = 0;
    for (const Prueba& prueba : registro_de_pruebas()) {
        try {
            prueba.cuerpo();
            std::cout << "  ok     " << prueba.nombre << '\n';
        } catch (const Falla& falla) {
            ++fallas;
            std::cout << "  FALLA  " << prueba.nombre << "\n         " << falla.mensaje << '\n';
        } catch (const std::exception& error) {
            ++fallas;
            std::cout << "  FALLA  " << prueba.nombre << "\n         excepcion: " << error.what() << '\n';
        }
    }
    std::cout << '\n' << registro_de_pruebas().size() << " pruebas, " << fallas << " fallas\n";
    return fallas == 0 ? 0 : 1;
}
