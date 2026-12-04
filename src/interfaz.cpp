#include "interfaz.hpp"

#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace ui {

namespace {

const std::size_t ANCHO = 64;
bool usar_color = false;

std::string recortar(const std::string& texto) {
    std::size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) {
        return "";
    }
    std::size_t fin = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fin - inicio + 1);
}

std::string codigo(const std::string& estilo) {
    if (estilo == "titulo") return "1;36";
    if (estilo == "seccion") return "1;36";
    if (estilo == "opcion") return "1;33";
    if (estilo == "ok") return "32";
    if (estilo == "aviso") return "33";
    if (estilo == "error") return "31";
    if (estilo == "suave") return "2";
    return "1";
}

}

void preparar_terminal() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    const DWORD PROCESAR_SECUENCIAS = 0x0004;
    HANDLE salida = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD modo = 0;
    bool consola = GetConsoleMode(salida, &modo) != 0;
    usar_color = consola && SetConsoleMode(salida, modo | PROCESAR_SECUENCIAS) != 0 && _isatty(_fileno(stdout));
#else
    usar_color = isatty(fileno(stdout)) != 0;
#endif
    if (std::getenv("NO_COLOR") != nullptr) {
        usar_color = false;
    }
}

std::string color(const std::string& texto, const std::string& estilo) {
    if (!usar_color) {
        return texto;
    }
    return "\033[" + codigo(estilo) + "m" + texto + "\033[0m";
}

void linea(char caracter) {
    std::cout << "  " << color(std::string(ANCHO, caracter), "suave") << '\n';
}

void titulo(const std::string& texto) {
    std::cout << '\n';
    linea('=');
    std::cout << "    " << color(texto, "titulo") << '\n';
    linea('=');
}

void subtitulo(const std::string& texto) {
    std::string barra = "-- " + texto + " ";
    if (barra.size() < ANCHO) {
        barra += std::string(ANCHO - barra.size(), '-');
    }
    std::cout << "  " << color(barra, "seccion") << '\n';
}

void aviso(const std::string& texto) {
    std::cout << "  " << color("! " + texto, "aviso") << '\n';
}

void error(const std::string& texto) {
    std::cout << "  " << color("x " + texto, "error") << '\n';
}

void exito(const std::string& texto) {
    std::cout << "  " << color(texto, "ok") << '\n';
}

std::string leer_respuesta(const std::string& pregunta, const std::string& defecto) {
    std::cout << "  " << pregunta;
    if (!defecto.empty()) {
        std::cout << ' ' << color("[" + defecto + "]", "suave");
    }
    std::cout << ": " << std::flush;
    std::string respuesta;
    if (!std::getline(std::cin, respuesta)) {
        throw FinEntrada{};
    }
    return recortar(respuesta);
}

long long preguntar_numero(const std::string& pregunta, long long defecto, long long minimo, long long maximo) {
    while (true) {
        std::string respuesta = leer_respuesta(pregunta, std::to_string(defecto));
        if (respuesta.empty()) {
            return defecto;
        }
        try {
            std::size_t usado = 0;
            long long valor = std::stoll(respuesta, &usado);
            if (usado == respuesta.size() && valor >= minimo && valor <= maximo) {
                return valor;
            }
        } catch (const std::exception&) {
        }
        error("Escribe un numero entero entre " + std::to_string(minimo) + " y " + std::to_string(maximo) + ".");
    }
}

void pausa() {
    std::cout << "\n  " << color("Enter para volver al menu...", "suave") << std::flush;
    std::string ignorada;
    if (!std::getline(std::cin, ignorada)) {
        throw FinEntrada{};
    }
}

std::optional<std::vector<int>> leer_lista(const std::string& texto) {
    const long long MAXIMO_POR_RANGO = 100000;
    std::vector<int> numeros;
    std::string limpio;
    for (char c : texto) {
        if (!std::isspace(static_cast<unsigned char>(c))) {
            limpio += c;
        }
    }
    std::stringstream partes(limpio);
    std::string parte;
    auto es_numero = [](const std::string& s) {
        if (s.empty() || s.size() > 9) {
            return false;
        }
        for (char c : s) {
            if (!std::isdigit(static_cast<unsigned char>(c))) {
                return false;
            }
        }
        return true;
    };
    while (std::getline(partes, parte, ',')) {
        if (parte.empty()) {
            continue;
        }
        std::size_t guion = parte.find('-');
        if (guion == std::string::npos) {
            if (!es_numero(parte)) {
                return std::nullopt;
            }
            numeros.push_back(std::stoi(parte));
            continue;
        }
        std::string inicio = parte.substr(0, guion);
        std::string fin = parte.substr(guion + 1);
        if (!es_numero(inicio) || !es_numero(fin)) {
            return std::nullopt;
        }
        int a = std::stoi(inicio);
        int b = std::stoi(fin);
        if (a > b || static_cast<long long>(b) - a >= MAXIMO_POR_RANGO) {
            return std::nullopt;
        }
        for (int x = a; x <= b; ++x) {
            numeros.push_back(x);
        }
    }
    return numeros;
}

std::string compactar_lista(const std::vector<int>& numeros) {
    std::string texto;
    std::size_t i = 0;
    while (i < numeros.size()) {
        std::size_t j = i;
        while (j + 1 < numeros.size() && numeros[j + 1] == numeros[j] + 1) {
            ++j;
        }
        if (!texto.empty()) {
            texto += ",";
        }
        texto += std::to_string(numeros[i]);
        if (j > i + 1) {
            texto += "-" + std::to_string(numeros[j]);
        } else if (j == i + 1) {
            texto += "," + std::to_string(numeros[j]);
        }
        i = j + 1;
    }
    return texto;
}

std::string miles(double numero) {
    std::ostringstream base;
    base << std::fixed << std::setprecision(2) << std::fabs(numero);
    std::string texto = base.str();
    std::string entero = texto.substr(0, texto.find('.'));
    std::string decimales = texto.substr(texto.find('.') + 1);
    while (!decimales.empty() && decimales.back() == '0') {
        decimales.pop_back();
    }
    std::string con_comas;
    int contador = 0;
    for (auto it = entero.rbegin(); it != entero.rend(); ++it) {
        if (contador > 0 && contador % 3 == 0) {
            con_comas.insert(con_comas.begin(), ',');
        }
        con_comas.insert(con_comas.begin(), *it);
        ++contador;
    }
    if (numero < 0 && (con_comas != "0" || !decimales.empty())) {
        con_comas.insert(con_comas.begin(), '-');
    }
    return decimales.empty() ? con_comas : con_comas + "." + decimales;
}

std::string decimal(double numero, int decimales) {
    std::ostringstream texto;
    texto << std::fixed << std::setprecision(decimales) << numero;
    return texto.str();
}

std::string rellenar(const std::string& texto, std::size_t ancho) {
    if (texto.size() >= ancho) {
        return texto + " ";
    }
    return texto + std::string(ancho - texto.size(), ' ');
}

std::string minusculas(std::string texto) {
    for (char& c : texto) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return texto;
}

std::string mayusculas(std::string texto) {
    for (char& c : texto) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return texto;
}

}
