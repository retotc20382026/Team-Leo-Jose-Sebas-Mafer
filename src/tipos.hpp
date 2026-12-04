#pragma once

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct Lugar {
    int id;
    double lat;
    double lon;
    std::string nombre;
};

struct Calle {
    int origen;
    int destino;
    double distancia;
    bool un_sentido;
};

struct Capacidad {
    int origen;
    int destino;
    long long autos_hora;
};

struct Obra {
    int origen;
    int destino;
    double dias;
};

struct Suministro {
    std::string nombre;
    int peso;
    int valor;
};

using Grafo = std::unordered_map<int, std::vector<std::pair<int, double>>>;
