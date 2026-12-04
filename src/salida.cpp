#include "salida.hpp"

#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>

namespace {

const std::string CARPETA = "salida";

void preparar() {
    std::filesystem::create_directories(CARPETA);
}

std::string ahora() {
    std::time_t segundos = std::time(nullptr);
    char texto[32];
    std::strftime(texto, sizeof texto, "%Y-%m-%d %H:%M:%S", std::localtime(&segundos));
    return texto;
}

}

void guardar_resultado(const std::string& titulo, const std::vector<std::string>& lineas) {
    preparar();
    std::ofstream archivo(CARPETA + "/resultados.txt", std::ios::app);
    archivo << "=== " << titulo << " (" << ahora() << ") ===\n";
    for (const std::string& linea : lineas) {
        archivo << linea << '\n';
    }
    archivo << '\n';
}

void guardar_tiempo(const std::string& modulo, const std::string& algoritmo, long long tamano, double milisegundos) {
    preparar();
    std::string ruta = CARPETA + "/tiempos.csv";
    bool nuevo = !std::filesystem::exists(ruta);
    std::ofstream archivo(ruta, std::ios::app);
    if (nuevo) {
        archivo << "modulo,algoritmo,tamano,milisegundos\n";
    }
    archivo << modulo << ',' << algoritmo << ',' << tamano << ',' << std::fixed << std::setprecision(3) << milisegundos << '\n';
}
