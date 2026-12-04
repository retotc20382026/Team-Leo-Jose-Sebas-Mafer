#pragma once

#include <optional>
#include <string>
#include <vector>

namespace ui {

struct FinEntrada {};

void preparar_terminal();
std::string color(const std::string& texto, const std::string& estilo);
void titulo(const std::string& texto);
void subtitulo(const std::string& texto);
void linea(char caracter = '-');
void aviso(const std::string& texto);
void error(const std::string& texto);
void exito(const std::string& texto);
std::string leer_respuesta(const std::string& pregunta, const std::string& defecto);
long long preguntar_numero(const std::string& pregunta, long long defecto, long long minimo, long long maximo);
void pausa();
std::optional<std::vector<int>> leer_lista(const std::string& texto);
std::string compactar_lista(const std::vector<int>& numeros);
std::string miles(double numero);
std::string decimal(double numero, int decimales);
std::string rellenar(const std::string& texto, std::size_t ancho);
std::string minusculas(std::string texto);
std::string mayusculas(std::string texto);

}
