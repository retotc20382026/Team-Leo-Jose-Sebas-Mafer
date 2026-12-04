#pragma once

#include <functional>
#include <string>
#include <vector>

struct Prueba {
    std::string nombre;
    std::function<void()> cuerpo;
};

struct Falla {
    std::string mensaje;
};

inline std::vector<Prueba>& registro_de_pruebas() {
    static std::vector<Prueba> pruebas;
    return pruebas;
}

struct Registrar {
    Registrar(const std::string& nombre, std::function<void()> cuerpo) {
        registro_de_pruebas().push_back({nombre, cuerpo});
    }
};

#define URBAN_UNIR2(a, b) a##b
#define URBAN_UNIR(a, b) URBAN_UNIR2(a, b)
#define PRUEBA(nombre)                                                                         \
    static void URBAN_UNIR(prueba_, __LINE__)();                                               \
    static Registrar URBAN_UNIR(registro_, __LINE__)(nombre, URBAN_UNIR(prueba_, __LINE__)); \
    static void URBAN_UNIR(prueba_, __LINE__)()
#define VERIFICAR(condicion)                                                                                       \
    do {                                                                                                           \
        if (!(condicion)) {                                                                                        \
            throw Falla{std::string(__FILE__) + ":" + std::to_string(__LINE__) + " no se cumple: " + #condicion}; \
        }                                                                                                          \
    } while (false)
