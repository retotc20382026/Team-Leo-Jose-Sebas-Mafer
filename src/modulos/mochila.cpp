#include "modulos/mochila.hpp"

#include <algorithm>

ResultadoMochila mochila(int capacidad, const std::vector<Suministro>& suministros) {
    ResultadoMochila resultado{0, {}};
    if (capacidad < 0) {
        return resultado;
    }
    std::size_t n = suministros.size();
    std::size_t c = static_cast<std::size_t>(capacidad);
    std::vector<std::vector<long long>> tabla(n + 1, std::vector<long long>(c + 1, 0));
    for (std::size_t i = 1; i <= n; ++i) {
        std::size_t peso = static_cast<std::size_t>(std::max(0, suministros[i - 1].peso));
        long long valor = suministros[i - 1].valor;
        for (std::size_t w = 0; w <= c; ++w) {
            tabla[i][w] = tabla[i - 1][w];
            if (peso <= w && tabla[i - 1][w - peso] + valor > tabla[i][w]) {
                tabla[i][w] = tabla[i - 1][w - peso] + valor;
            }
        }
    }
    std::size_t w = c;
    for (std::size_t i = n; i > 0; --i) {
        if (tabla[i][w] != tabla[i - 1][w]) {
            resultado.elegidos.push_back(suministros[i - 1]);
            w -= static_cast<std::size_t>(std::max(0, suministros[i - 1].peso));
        }
    }
    std::reverse(resultado.elegidos.begin(), resultado.elegidos.end());
    resultado.valor = tabla[n][c];
    return resultado;
}
