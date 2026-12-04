#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <utility>
#include <vector>

int main(int argc, char** argv) {
    int lado = 300;
    long long largo_log = 10000000;
    try {
        if (argc > 1) {
            lado = std::stoi(argv[1]);
        }
        if (argc > 2) {
            largo_log = std::stoll(argv[2]);
        }
    } catch (const std::exception&) {
        std::cout << "Uso: generar_stress [lado] [largo_del_log]\n";
        return 1;
    }
    if (lado < 2 || largo_log < 0) {
        std::cout << "El lado debe ser al menos 2 y el largo del log no puede ser negativo.\n";
        return 1;
    }
    const std::string carpeta = "datos_stress";
    std::filesystem::create_directories(carpeta);
    std::mt19937 azar(1);
    auto entre = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(azar); };
    int total = lado * lado;

    std::ofstream nodos(carpeta + "/nodos.csv");
    nodos << "ID,Latitud,Longitud,Nombre\n";
    for (int i = 1; i <= total; ++i) {
        int fila = (i - 1) / lado;
        int columna = (i - 1) % lado;
        nodos << i << ',' << 19.0 + fila * 0.001 << ',' << -99.0 + columna * 0.001 << ",Calle " << i << '\n';
    }

    std::vector<std::pair<int, int>> pares;
    for (int i = 1; i <= total; ++i) {
        int fila = (i - 1) / lado;
        int columna = (i - 1) % lado;
        if (columna + 1 < lado) {
            pares.push_back({i, i + 1});
        }
        if (fila + 1 < lado) {
            pares.push_back({i, i + lado});
        }
    }
    std::ofstream calles(carpeta + "/calles.csv");
    std::ofstream capacidades(carpeta + "/capacidades.csv");
    calles << "Origen_ID,Destino_ID,Distancia_Metros,Es_Un_Sentido\n";
    capacidades << "Origen_ID,Destino_ID,Capacidad_Autos_Hora\n";
    for (const auto& [o, d] : pares) {
        calles << o << ',' << d << ',' << entre(50, 900) << ',' << (entre(1, 100) <= 5 ? "True" : "False") << '\n';
        capacidades << o << ',' << d << ',' << entre(500, 3000) << '\n';
        capacidades << d << ',' << o << ',' << entre(500, 3000) << '\n';
    }

    std::ofstream obras(carpeta + "/obras.csv");
    obras << "Origen_ID,Destino_ID,Duracion_Dias\n";
    for (int i = 1; i <= 20000; ++i) {
        obras << i << ',' << i + 1 << ',' << entre(1, 9) << '\n';
        if (i + 5 <= 20001) {
            obras << i << ',' << i + 5 << ',' << entre(1, 30) << '\n';
        }
    }

    std::ofstream suministros(carpeta + "/suministros.csv");
    suministros << "Nombre,Peso,Valor\n";
    for (int i = 1; i <= 500; ++i) {
        suministros << "Item " << i << ',' << entre(1, 40) << ',' << entre(5, 200) << '\n';
    }

    const std::string letras = "VVVVVVRRRAAB";
    std::ofstream log(carpeta + "/traffic_logs.txt", std::ios::binary);
    std::string bloque;
    long long escritos = 0;
    while (escritos < largo_log) {
        long long tamano = std::min<long long>(1000000, largo_log - escritos);
        bloque.resize(static_cast<std::size_t>(tamano));
        for (char& c : bloque) {
            c = letras[static_cast<std::size_t>(entre(0, static_cast<int>(letras.size()) - 1))];
        }
        log << bloque;
        escritos += tamano;
    }

    std::cout << "Listo en " << carpeta << "/: " << total << " lugares, " << pares.size() << " calles, " << largo_log
              << " letras de registro.\n";
    return 0;
}
