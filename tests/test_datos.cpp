#include "cargador.hpp"
#include "prueba.hpp"

PRUEBA("datos: carga los CSV de muestra") {
    Datos datos = cargar_datos("datos");
    VERIFICAR(datos.lugares.size() == 15);
    VERIFICAR(datos.calles.size() == 22);
    VERIFICAR(!datos.logs.empty());
}

PRUEBA("datos: el JSON trae lo mismo que los CSV") {
    Datos datos = cargar_desde_json("datos/sample_data.json");
    VERIFICAR(datos.lugares.size() == 15);
    VERIFICAR(datos.calles.size() == 22);
    VERIFICAR(datos.lugares[0].nombre == "Palacio de Gobierno");
}
