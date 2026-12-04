#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "tipos.hpp"

struct Datos {
    std::vector<Lugar> lugares;
    std::vector<Calle> calles;
    Grafo grafo;
    std::vector<Capacidad> capacidades;
    std::vector<Obra> obras;
    std::vector<Suministro> suministros;
    std::string logs;
    std::string archivo_logs;
};

class ErrorDatos : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

Grafo construir_grafo(const std::vector<int>& ids, const std::vector<Calle>& calles);
Datos cargar_desde_csv(const std::string& carpeta);
Datos cargar_desde_json(const std::string& ruta);
Datos cargar_datos(const std::string& carpeta);
