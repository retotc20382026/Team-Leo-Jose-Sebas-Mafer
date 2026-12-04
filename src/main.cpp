#include <algorithm>
#include <chrono>
#include <exception>
#include <functional>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "cargador.hpp"
#include "interfaz.hpp"
#include "lugares.hpp"
#include "modulos/dag.hpp"
#include "modulos/dijkstra.hpp"
#include "modulos/flujo.hpp"
#include "modulos/kmp.hpp"
#include "modulos/kruskal.hpp"
#include "modulos/mochila.hpp"
#include "modulos/trie.hpp"
#include "modulos/tsp.hpp"
#include "salida.hpp"

namespace {

struct Contexto {
    std::string carpeta;
    Datos datos;
    Lugares lugares;

    Contexto(std::string nombre_carpeta, Datos cargados)
        : carpeta(std::move(nombre_carpeta)), datos(std::move(cargados)), lugares(datos.lugares) {}
};

template <typename Funcion>
double medir(Funcion&& funcion) {
    auto inicio = std::chrono::steady_clock::now();
    funcion();
    std::chrono::duration<double, std::milli> lapso = std::chrono::steady_clock::now() - inicio;
    return lapso.count();
}

std::string par(const std::string& etiqueta, const std::string& valor) {
    return ui::rellenar(etiqueta, 20) + valor;
}

void mostrar(const std::string& titulo, const std::vector<std::string>& lineas, const std::string& modulo,
             const std::string& algoritmo, long long tamano, double milisegundos) {
    std::cout << '\n';
    ui::subtitulo(titulo);
    for (const std::string& linea : lineas) {
        std::cout << "  " << linea << '\n';
    }
    std::string tiempo = ui::decimal(milisegundos, 3) + " ms";
    std::cout << "\n  " << ui::color("Tiempo del algoritmo: " + tiempo, "ok") << ui::color("   (guardado en salida/)", "suave") << '\n';
    std::vector<std::string> para_archivo = lineas;
    para_archivo.push_back("Tiempo: " + tiempo);
    guardar_resultado(titulo, para_archivo);
    guardar_tiempo(modulo, algoritmo, tamano, milisegundos);
}

std::vector<std::string> lista_de_paradas(const Contexto& ctx, const std::vector<int>& camino) {
    std::vector<std::string> lineas;
    if (camino.size() <= 16) {
        for (std::size_t i = 0; i < camino.size(); ++i) {
            lineas.push_back("  " + ui::rellenar(std::to_string(i + 1) + ".", 4) + ctx.lugares.etiqueta(camino[i]));
        }
        return lineas;
    }
    std::string texto = "  ";
    for (std::size_t i = 0; i < 5; ++i) {
        texto += std::to_string(camino[i]) + " -> ";
    }
    texto += "...";
    for (std::size_t i = camino.size() - 5; i < camino.size(); ++i) {
        texto += " -> " + std::to_string(camino[i]);
    }
    lineas.push_back(texto);
    return lineas;
}

void listar_lugares(const Contexto& ctx) {
    const std::size_t LIMITE = 40;
    const std::vector<int>& ids = ctx.lugares.ids();
    std::cout << '\n';
    ui::subtitulo("Lugares de la ciudad (" + ui::miles(static_cast<double>(ids.size())) + ")");
    for (std::size_t i = 0; i < ids.size() && i < LIMITE; ++i) {
        std::cout << "  " << ui::color(ui::rellenar(std::to_string(ids[i]), 7), "opcion") << ctx.lugares.nombre(ids[i]) << '\n';
    }
    if (ids.size() > LIMITE) {
        std::cout << "  ... y " << ui::miles(static_cast<double>(ids.size() - LIMITE))
                  << " mas. Para elegir uno escribe su numero o parte de su nombre.\n";
    }
}

int pedir_lugar(const Contexto& ctx, const std::string& pregunta, int defecto) {
    while (true) {
        std::string respuesta = ui::leer_respuesta(pregunta + " (numero o nombre)", ctx.lugares.etiqueta(defecto));
        if (respuesta.empty()) {
            return defecto;
        }
        std::string orden = ui::minusculas(respuesta);
        if (orden == "l" || orden == "?") {
            listar_lugares(ctx);
            continue;
        }
        std::vector<int> encontrados = ctx.lugares.buscar(respuesta, 9);
        if (encontrados.empty()) {
            ui::error("No encontre \"" + respuesta + "\". Escribe L para ver la lista de lugares.");
            continue;
        }
        if (encontrados.size() == 1) {
            std::cout << "    -> " << ctx.lugares.etiqueta(encontrados[0]) << '\n';
            return encontrados[0];
        }
        std::size_t visibles = std::min<std::size_t>(encontrados.size(), 8);
        std::cout << "    Encontre varios:\n";
        for (std::size_t i = 0; i < visibles; ++i) {
            std::cout << "      " << ui::color(std::to_string(i + 1) + ")", "opcion") << ' ' << ctx.lugares.etiqueta(encontrados[i]) << '\n';
        }
        if (encontrados.size() > visibles) {
            std::cout << "      ... hay mas. Escribe mas letras para acotar.\n";
        }
        long long eleccion = ui::preguntar_numero("  Cual eliges", 1, 1, static_cast<long long>(visibles));
        int id = encontrados[static_cast<std::size_t>(eleccion - 1)];
        std::cout << "    -> " << ctx.lugares.etiqueta(id) << '\n';
        return id;
    }
}

void autocompletar_con(const Contexto& ctx, const std::string& prefijo) {
    std::vector<std::string> sugerencias;
    double ms = medir([&] { sugerencias = ctx.lugares.trie().buscar_prefijo(prefijo, 5); });
    std::vector<std::string> lineas = {
        par("Prefijo", "\"" + prefijo + "\""),
        par("Pasos en el arbol", std::to_string(normalizar(prefijo).size()) + " (uno por letra, sin importar cuantas calles haya)"),
    };
    if (sugerencias.empty()) {
        lineas.push_back("Sin resultados para ese inicio.");
    } else {
        lineas.push_back("Sugerencias:");
        for (std::size_t i = 0; i < sugerencias.size(); ++i) {
            lineas.push_back("  " + std::to_string(i + 1) + ". " + sugerencias[i]);
        }
    }
    mostrar("Autocompletar calle (Trie)", lineas, "Cadenas", "Trie", static_cast<long long>(ctx.datos.lugares.size()), ms);
}

void autocompletar(Contexto& ctx) {
    ui::titulo("1  Autocompletar el nombre de una calle");
    std::cout << "  Escribe el inicio de un nombre y te sugiero los lugares que empiezan asi.\n"
              << "  Puedes probar varias veces. Enter sin escribir nada para volver al menu.\n";
    while (true) {
        std::cout << '\n';
        std::string prefijo = ui::leer_respuesta("Inicio del nombre", "");
        if (prefijo.empty()) {
            return;
        }
        autocompletar_con(ctx, prefijo);
    }
}

void buscar_patron_con(const Contexto& ctx, const std::string& patron) {
    std::vector<std::size_t> posiciones;
    double ms = medir([&] { posiciones = buscar_kmp(ctx.datos.logs, patron); });
    std::vector<std::string> lineas = {
        par("Archivo", ctx.datos.archivo_logs),
        par("Largo del registro", ui::miles(static_cast<double>(ctx.datos.logs.size())) + " letras"),
        par("Patron", patron),
        par("Apariciones", ui::miles(static_cast<double>(posiciones.size()))),
    };
    if (!posiciones.empty()) {
        std::string primeras;
        for (std::size_t i = 0; i < posiciones.size() && i < 10; ++i) {
            primeras += (i ? ", " : "") + std::to_string(posiciones[i]);
        }
        lineas.push_back(par("Primeras posiciones", primeras));
    }
    mostrar("Buscar patron en el trafico (KMP)", lineas, "Cadenas", "KMP", static_cast<long long>(ctx.datos.logs.size()), ms);
}

void buscar_patron(Contexto& ctx) {
    ui::titulo("2  Buscar un patron en el registro de trafico");
    if (ctx.datos.logs.empty()) {
        ui::aviso("No hay registro de trafico en la carpeta de datos (traffic_logs.txt).");
        return;
    }
    std::cout << "  Letras del registro: V verde, R rojo, A amarillo, B bloqueo. Ejemplo: RRVAR\n\n";
    while (true) {
        std::string patron = ui::mayusculas(ui::leer_respuesta("Patron a buscar", "RRVAR"));
        if (patron.empty()) {
            patron = "RRVAR";
        }
        if (patron.find_first_not_of("VRAB") != std::string::npos) {
            ui::error("Usa solo las letras V, R, A y B.");
            continue;
        }
        buscar_patron_con(ctx, patron);
        return;
    }
}

void ruta_emergencia_con(const Contexto& ctx, int origen, int destino) {
    ResultadoDijkstra resultado;
    double ms = medir([&] { resultado = dijkstra(ctx.datos.grafo, origen, destino); });
    std::vector<int> camino = reconstruir_camino(resultado, origen, destino);
    std::vector<std::string> lineas = {par("Desde", ctx.lugares.etiqueta(origen)), par("Hasta", ctx.lugares.etiqueta(destino))};
    if (camino.empty()) {
        lineas.push_back("No hay ruta entre esos lugares (revisa las calles de un solo sentido).");
    } else {
        lineas.push_back(par("Distancia total", ui::miles(resultado.distancia.at(destino)) + " m"));
        lineas.push_back(par("Paradas", std::to_string(camino.size())));
        lineas.push_back("Ruta:");
        for (const std::string& parada : lista_de_paradas(ctx, camino)) {
            lineas.push_back(parada);
        }
    }
    mostrar("Ruta de emergencia (Dijkstra)", lineas, "Ruteo", "Dijkstra", static_cast<long long>(ctx.datos.grafo.size()), ms);
}

void ruta_emergencia(Contexto& ctx) {
    ui::titulo("3  Ruta mas corta para una ambulancia");
    std::cout << "  Puedes escribir el numero del lugar o parte de su nombre (por ejemplo \"hospital\").\n"
              << "  Escribe L para ver la lista.\n\n";
    const std::vector<int>& ids = ctx.lugares.ids();
    int origen = pedir_lugar(ctx, "Origen", ids.front());
    int destino = pedir_lugar(ctx, "Destino", ids.back());
    if (origen == destino) {
        ui::aviso("El origen y el destino son el mismo lugar.");
    }
    ruta_emergencia_con(ctx, origen, destino);
}

void ruta_obras_con(const Contexto& ctx) {
    std::optional<ResultadoDag> resultado;
    double ms = medir([&] { resultado = camino_critico(ctx.datos.obras); });
    std::vector<std::string> lineas;
    if (!resultado) {
        lineas.push_back("Las obras tienen un ciclo: no es un DAG y no se pueden ordenar.");
    } else {
        std::string orden;
        for (std::size_t i = 0; i < resultado->orden.size() && i < 20; ++i) {
            orden += (i ? ", " : "") + std::to_string(resultado->orden[i]);
        }
        if (resultado->orden.size() > 20) {
            orden += ", ... (" + ui::miles(static_cast<double>(resultado->orden.size())) + " hitos)";
        }
        std::string camino;
        if (resultado->camino.size() <= 20) {
            for (std::size_t i = 0; i < resultado->camino.size(); ++i) {
                camino += (i ? " -> " : "") + std::to_string(resultado->camino[i]);
            }
        } else {
            camino = std::to_string(resultado->camino.front()) + " -> ... -> " + std::to_string(resultado->camino.back()) + " (" +
                     ui::miles(static_cast<double>(resultado->camino.size())) + " hitos)";
        }
        lineas.push_back(par("Obras", ui::miles(static_cast<double>(ctx.datos.obras.size()))));
        lineas.push_back(par("Orden topologico", orden));
        lineas.push_back(par("Camino critico", camino));
        lineas.push_back(par("Duracion total", ui::miles(resultado->duracion) + " dias"));
        lineas.push_back("Si una obra del camino critico se atrasa, se atrasa todo el proyecto.");
    }
    mostrar("Camino critico de obras (DAG)", lineas, "Ruteo", "DAG", static_cast<long long>(ctx.datos.obras.size()), ms);
}

void ruta_obras(Contexto& ctx) {
    ui::titulo("4  Camino critico de las obras");
    if (ctx.datos.obras.empty()) {
        ui::aviso("No hay obras cargadas (obras.csv).");
        return;
    }
    std::cout << "  Cada obra depende de otras. Busco la cadena mas larga, que decide cuando termina todo.\n";
    ruta_obras_con(ctx);
}

void fibra_optica_con(const Contexto& ctx) {
    std::vector<int> ids;
    for (const Lugar& lugar : ctx.datos.lugares) {
        ids.push_back(lugar.id);
    }
    ResultadoKruskal resultado;
    double ms = medir([&] { resultado = kruskal(ids, ctx.datos.calles); });
    std::vector<std::string> lineas;
    if (resultado.elegidas.size() + 1 < ids.size()) {
        lineas.push_back("Aviso: hay zonas sin conexion entre si; se obtuvo un bosque.");
    }
    lineas.push_back(par("Calles elegidas", ui::miles(static_cast<double>(resultado.elegidas.size()))));
    lineas.push_back(par("Fibra total", ui::miles(resultado.total) + " m"));
    lineas.push_back("Primeras calles donde va la fibra:");
    for (std::size_t i = 0; i < resultado.elegidas.size() && i < 10; ++i) {
        const Calle& c = resultado.elegidas[i];
        lineas.push_back("  " + ctx.lugares.etiqueta(c.origen) + " - " + ctx.lugares.etiqueta(c.destino) + ": " + ui::miles(c.distancia) + " m");
    }
    if (resultado.elegidas.size() > 10) {
        lineas.push_back("  ... y " + ui::miles(static_cast<double>(resultado.elegidas.size() - 10)) + " mas");
    }
    mostrar("Fibra optica (Kruskal)", lineas, "Infraestructura", "Kruskal", static_cast<long long>(ids.size()), ms);
}

void fibra_optica(Contexto& ctx) {
    ui::titulo("5  Red de fibra optica mas barata");
    std::cout << "  Conecto todos los lugares con la menor cantidad de fibra, sin cables de mas.\n";
    fibra_optica_con(ctx);
}

void evacuacion_con(const Contexto& ctx, int fuente, int sumidero) {
    ResultadoFlujo resultado;
    double ms = medir([&] { resultado = flujo_maximo(ctx.datos.capacidades, fuente, sumidero); });
    std::vector<std::string> lineas = {
        par("Desde", ctx.lugares.etiqueta(fuente)),
        par("Hasta", ctx.lugares.etiqueta(sumidero)),
        par("Flujo maximo", ui::miles(static_cast<double>(resultado.flujo)) + " autos por hora"),
        "Cuellos de botella:",
    };
    if (resultado.cuellos.empty()) {
        lineas.push_back("  ninguno");
    }
    for (std::size_t i = 0; i < resultado.cuellos.size() && i < 10; ++i) {
        const Capacidad& c = resultado.cuellos[i];
        lineas.push_back("  " + ctx.lugares.etiqueta(c.origen) + " -> " + ctx.lugares.etiqueta(c.destino) + ": " +
                         ui::miles(static_cast<double>(c.autos_hora)) + " autos/h");
    }
    if (resultado.cuellos.size() > 10) {
        lineas.push_back("  ... y " + ui::miles(static_cast<double>(resultado.cuellos.size() - 10)) + " mas");
    }
    if (!resultado.cuellos.empty()) {
        lineas.push_back("Solo ampliar estas calles aumenta la capacidad de evacuacion.");
    }
    mostrar("Evacuacion (flujo maximo, Edmonds-Karp)", lineas, "Infraestructura", "Edmonds-Karp",
            static_cast<long long>(ctx.datos.capacidades.size()), ms);
}

void evacuacion(Contexto& ctx) {
    ui::titulo("6  Cuantos autos por hora se pueden evacuar");
    if (ctx.datos.capacidades.empty()) {
        ui::aviso("No hay capacidades cargadas (capacidades.csv).");
        return;
    }
    std::cout << "  Elige de donde sale la gente (fuente) y a donde llega (salida de la ciudad).\n\n";
    const std::vector<int>& ids = ctx.lugares.ids();
    int fuente = pedir_lugar(ctx, "Fuente", ids.front());
    int sumidero = pedir_lugar(ctx, "Salida", ids.back());
    if (fuente == sumidero) {
        ui::error("La fuente y la salida deben ser lugares distintos.");
        return;
    }
    evacuacion_con(ctx, fuente, sumidero);
}

void cargar_camion_con(const Contexto& ctx, int capacidad) {
    ResultadoMochila resultado;
    double ms = medir([&] { resultado = mochila(capacidad, ctx.datos.suministros); });
    int peso = 0;
    for (const Suministro& s : resultado.elegidos) {
        peso += s.peso;
    }
    std::vector<std::string> lineas = {
        par("Capacidad", std::to_string(capacidad) + " kg"),
        par("Valor maximo", ui::miles(static_cast<double>(resultado.valor))),
        par("Peso cargado", std::to_string(peso) + " de " + std::to_string(capacidad) + " kg"),
        "Suministros que van en el camion:",
    };
    for (std::size_t i = 0; i < resultado.elegidos.size() && i < 30; ++i) {
        const Suministro& s = resultado.elegidos[i];
        lineas.push_back("  - " + s.nombre + " (" + std::to_string(s.peso) + " kg, valor " + std::to_string(s.valor) + ")");
    }
    if (resultado.elegidos.size() > 30) {
        lineas.push_back("  ... y " + std::to_string(resultado.elegidos.size() - 30) + " mas");
    }
    mostrar("Carga del camion (Mochila 0/1)", lineas, "Logistica", "Mochila DP",
            static_cast<long long>(ctx.datos.suministros.size()) * capacidad, ms);
}

void cargar_camion(Contexto& ctx) {
    ui::titulo("7  Cargar el camion de rescate");
    if (ctx.datos.suministros.empty()) {
        ui::aviso("No hay suministros cargados (suministros.csv).");
        return;
    }
    std::cout << "  Hay " << ctx.datos.suministros.size() << " suministros disponibles. El programa elige los que dan mas valor.\n\n";
    int capacidad = static_cast<int>(ui::preguntar_numero("Capacidad del camion en kg", 50, 0, 10000));
    cargar_camion_con(ctx, capacidad);
}

void agente_viajero_con(const Contexto& ctx, const std::vector<int>& seleccion) {
    Matriz matriz;
    double ms_matriz = medir([&] { matriz = matriz_de_distancias(ctx.datos.grafo, seleccion); });
    ResultadoTsp resultado;
    double ms = medir([&] { resultado = tsp_ramificacion_poda(matriz); });
    std::vector<std::string> lineas = {par("Lugares a visitar", std::to_string(seleccion.size()))};
    if (resultado.ruta.empty() || resultado.costo == std::numeric_limits<double>::infinity()) {
        lineas.push_back("No existe un recorrido que visite todos y regrese (revisa las calles de un sentido).");
    } else {
        std::vector<int> camino;
        for (int i : resultado.ruta) {
            camino.push_back(seleccion[static_cast<std::size_t>(i)]);
        }
        lineas.push_back(par("Recorrido total", ui::miles(resultado.costo) + " m"));
        lineas.push_back(par("Ramas podadas", ui::miles(static_cast<double>(resultado.podadas))));
        lineas.push_back(par("Estados explorados", ui::miles(static_cast<double>(resultado.visitadas))));
        lineas.push_back(par("Matriz (Dijkstra)", ui::decimal(ms_matriz, 3) + " ms"));
        lineas.push_back("Ruta (sale y regresa al primero):");
        for (const std::string& parada : lista_de_paradas(ctx, camino)) {
            lineas.push_back(parada);
        }
    }
    mostrar("Ruta de recoleccion (Agente viajero con poda)", lineas, "Logistica", "TSP B&B",
            static_cast<long long>(seleccion.size()), ms);
}

void agente_viajero(Contexto& ctx) {
    ui::titulo("8  Ruta de recoleccion de valores");
    const std::vector<int>& ids = ctx.lugares.ids();
    std::vector<int> defecto(ids.begin(), ids.begin() + static_cast<long>(std::min<std::size_t>(12, ids.size())));
    std::cout << "  Escribe los numeros de los lugares a visitar, separados por coma o como rango.\n"
              << "  Ejemplos: 1,4,7,9   o   1-12   o   1-5,9,11. Entre 2 y 15 lugares.\n\n";
    while (true) {
        std::string respuesta = ui::leer_respuesta("Lugares", ui::compactar_lista(defecto));
        std::vector<int> seleccion = defecto;
        if (!respuesta.empty()) {
            std::optional<std::vector<int>> leida = ui::leer_lista(respuesta);
            if (!leida) {
                ui::error("No entendi la lista. Usa numeros, comas y guiones, por ejemplo 1-12.");
                continue;
            }
            seleccion = *leida;
        }
        if (seleccion.size() < 2 || seleccion.size() > 15) {
            ui::error("Elige entre 2 y 15 lugares (elegiste " + std::to_string(seleccion.size()) + ").");
            continue;
        }
        std::set<int> unicos(seleccion.begin(), seleccion.end());
        if (unicos.size() != seleccion.size()) {
            ui::error("Hay lugares repetidos en la lista.");
            continue;
        }
        auto faltante = std::find_if(seleccion.begin(), seleccion.end(), [&](int id) { return !ctx.lugares.existe(id); });
        if (faltante != seleccion.end()) {
            ui::error("El lugar " + std::to_string(*faltante) + " no existe. Escribe L en otra opcion para ver la lista.");
            continue;
        }
        if (seleccion.size() > 13) {
            ui::aviso("Con mas de 13 lugares puede tardar unos segundos.");
        }
        agente_viajero_con(ctx, seleccion);
        return;
    }
}

void demo(Contexto& ctx) {
    ui::titulo("9  Demo: los 8 algoritmos con valores de ejemplo");
    const std::vector<int>& ids = ctx.lugares.ids();
    std::string prefijo = normalizar(ctx.lugares.nombre(ids.front())).substr(0, 2);
    autocompletar_con(ctx, prefijo);
    if (!ctx.datos.logs.empty()) {
        buscar_patron_con(ctx, "RRVAR");
    }
    ruta_emergencia_con(ctx, ids.front(), ids.back());
    if (!ctx.datos.obras.empty()) {
        ruta_obras_con(ctx);
    }
    fibra_optica_con(ctx);
    if (!ctx.datos.capacidades.empty()) {
        evacuacion_con(ctx, ids.front(), ids.back());
    }
    if (!ctx.datos.suministros.empty()) {
        cargar_camion_con(ctx, 50);
    }
    std::vector<int> primeros(ids.begin(), ids.begin() + static_cast<long>(std::min<std::size_t>(12, ids.size())));
    if (primeros.size() >= 2) {
        agente_viajero_con(ctx, primeros);
    }
    std::cout << '\n';
    ui::exito("Listo. Resultados en salida/resultados.txt y tiempos en salida/tiempos.csv");
}

void ayuda() {
    ui::titulo("Ayuda: como usar Urban OS");
    std::cout << "  1. Elige una opcion escribiendo su numero y Enter.\n"
              << "  2. El programa te hace preguntas. Si solo das Enter, usa el valor entre [corchetes].\n"
              << "  3. Para un lugar puedes escribir su numero (9) o parte de su nombre (bomberos).\n"
              << "     Si hay varios parecidos, te muestra una lista para elegir. L muestra todos.\n"
              << "  4. Cada resultado dice cuanto tardo el algoritmo y se guarda en la carpeta salida/.\n"
              << "  5. La opcion 9 corre los 8 algoritmos seguidos; sirve para una demo rapida.\n\n"
              << "  Que hace cada opcion:\n"
              << "    1 Trie            sugiere calles mientras escribes, en tiempo O(L)\n"
              << "    2 KMP             busca un patron (como RRVAR) en el registro de semaforos\n"
              << "    3 Dijkstra        ruta mas corta entre dos lugares, respeta un solo sentido\n"
              << "    4 DAG             cadena de obras que decide cuando termina el proyecto\n"
              << "    5 Kruskal         conecta todos los lugares con la menor fibra posible\n"
              << "    6 Flujo maximo    autos por hora que salen de la ciudad y sus cuellos de botella\n"
              << "    7 Mochila         que suministros cargar sin pasarse del peso\n"
              << "    8 Agente viajero  recorrido mas corto que visita varios lugares y regresa\n\n"
              << "  Otra ciudad: ./urban_os carpeta   Demo directa: ./urban_os --demo\n";
}

void mostrar_menu() {
    struct Opcion {
        std::string tecla;
        std::string texto;
        std::string algoritmo;
    };
    struct Seccion {
        std::string nombre;
        std::vector<Opcion> opciones;
    };
    static const std::vector<Seccion> secciones = {
        {"CADENAS", {{"1", "Autocompletar el nombre de una calle", "Trie"}, {"2", "Buscar un patron en el registro de trafico", "KMP"}}},
        {"RUTEO DE EMERGENCIAS", {{"3", "Ruta mas corta para una ambulancia", "Dijkstra"}, {"4", "Camino critico de las obras", "DAG"}}},
        {"INFRAESTRUCTURA Y EVACUACION", {{"5", "Red de fibra optica mas barata", "Kruskal"}, {"6", "Cuantos autos se pueden evacuar", "Flujo maximo"}}},
        {"LOGISTICA", {{"7", "Cargar el camion de rescate", "Mochila"}, {"8", "Ruta de recoleccion de valores", "Agente viajero"}}},
    };
    std::cout << '\n';
    for (const Seccion& seccion : secciones) {
        std::cout << "  " << ui::color(seccion.nombre, "seccion") << '\n';
        for (const Opcion& o : seccion.opciones) {
            std::cout << "    " << ui::color(o.tecla, "opcion") << "  " << ui::rellenar(o.texto, 45) << ui::color(o.algoritmo, "suave") << '\n';
        }
    }
    ui::linea();
    std::cout << "    " << ui::color("9", "opcion") << "  Demo: correr los 8 con valores de ejemplo\n"
              << "    " << ui::color("L", "opcion") << "  Ver lugares     " << ui::color("A", "opcion") << "  Ayuda     "
              << ui::color("0", "opcion") << "  Salir\n"
              << "  " << ui::color("En cada pregunta, Enter usa el valor entre [corchetes].", "suave") << "\n\n";
}

void bienvenida(const Contexto& ctx, double ms_carga) {
    ui::titulo("URBAN OS  |  Motor algoritmico para una Smart City");
    std::cout << "    Datos de \"" << ctx.carpeta << "\": " << ui::miles(static_cast<double>(ctx.datos.lugares.size())) << " lugares, "
              << ui::miles(static_cast<double>(ctx.datos.calles.size())) << " calles, "
              << ui::miles(static_cast<double>(ctx.datos.logs.size())) << " letras de registro\n"
              << "    Cargados en " << ui::decimal(ms_carga, 1) << " ms\n";
}

void imprimir_uso() {
    std::cout << "Uso: urban_os [carpeta_de_datos] [--demo]\n"
              << "  carpeta_de_datos  carpeta con nodos.csv y calles.csv (o sample_data.json). Por defecto: datos\n"
              << "  --demo            corre los 8 algoritmos con valores de ejemplo y termina\n";
}

}

int main(int argc, char** argv) {
    ui::preparar_terminal();
    std::string carpeta = "datos";
    bool solo_demo = false;
    for (int i = 1; i < argc; ++i) {
        std::string argumento = argv[i];
        if (argumento == "-h" || argumento == "--help" || argumento == "--ayuda") {
            imprimir_uso();
            return 0;
        }
        if (argumento == "--demo") {
            solo_demo = true;
        } else {
            carpeta = argumento;
        }
    }
    std::unique_ptr<Contexto> ctx;
    double ms_carga = 0;
    try {
        Datos datos;
        ms_carga = medir([&] { datos = cargar_datos(carpeta); });
        if (datos.lugares.empty()) {
            throw ErrorDatos("La carpeta \"" + carpeta + "\" no tiene lugares en nodos.csv");
        }
        long long cantidad = static_cast<long long>(datos.lugares.size());
        double ms_trie = medir([&] { ctx = std::make_unique<Contexto>(carpeta, std::move(datos)); });
        guardar_tiempo("Datos", "Carga de dataset", cantidad, ms_carga);
        guardar_tiempo("Cadenas", "Trie construccion", cantidad, ms_trie);
    } catch (const ErrorDatos& e) {
        ui::error(e.what());
        std::cout << "  Revisa la carpeta o indica otra, por ejemplo: ./urban_os datos\n";
        return 1;
    }
    bienvenida(*ctx, ms_carga);
    if (solo_demo) {
        demo(*ctx);
        return 0;
    }
    const std::map<std::string, std::function<void(Contexto&)>> acciones = {
        {"1", autocompletar}, {"2", buscar_patron}, {"3", ruta_emergencia}, {"4", ruta_obras}, {"5", fibra_optica},
        {"6", evacuacion},    {"7", cargar_camion}, {"8", agente_viajero},  {"9", demo},
    };
    try {
        while (true) {
            mostrar_menu();
            std::string opcion = ui::minusculas(ui::leer_respuesta("Elige una opcion", ""));
            if (opcion.empty()) {
                continue;
            }
            if (opcion == "0" || opcion == "s" || opcion == "q" || opcion == "salir") {
                break;
            }
            if (opcion == "a" || opcion == "?" || opcion == "ayuda") {
                ayuda();
                ui::pausa();
                continue;
            }
            if (opcion == "l") {
                listar_lugares(*ctx);
                ui::pausa();
                continue;
            }
            auto accion = acciones.find(opcion);
            if (accion == acciones.end()) {
                ui::error("No existe la opcion \"" + opcion + "\". Escribe un numero del 0 al 9, A para ayuda o L para lugares.");
                continue;
            }
            try {
                accion->second(*ctx);
            } catch (const ui::FinEntrada&) {
                throw;
            } catch (const std::exception& e) {
                ui::error(std::string("Algo salio mal: ") + e.what());
            }
            if (opcion != "1") {
                ui::pausa();
            }
        }
    } catch (const ui::FinEntrada&) {
        std::cout << '\n';
    }
    std::cout << "\n  Hasta luego.\n";
    return 0;
}
