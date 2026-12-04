#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct Json {
    enum class Tipo { Nulo, Booleano, Numero, Texto, Lista, Objeto };
    Tipo tipo = Tipo::Nulo;
    double numero = 0;
    std::string texto;
    std::vector<Json> lista;
    std::vector<std::string> claves;
    std::vector<Json> valores;

    const Json* campo(const std::string& nombre) const {
        for (std::size_t i = 0; i < claves.size(); ++i) {
            if (claves[i] == nombre) {
                return &valores[i];
            }
        }
        return nullptr;
    }

    std::string etiqueta(const std::string& nombre) const {
        const Json* tags = campo("tags");
        if (tags == nullptr) {
            tags = campo("properties");
        }
        if (tags == nullptr) {
            return "";
        }
        const Json* valor = tags->campo(nombre);
        return valor != nullptr && valor->tipo == Tipo::Texto ? valor->texto : "";
    }
};

class LectorJson {
public:
    explicit LectorJson(const std::string& texto) : s(texto) {}

    Json leer() {
        return valor();
    }

private:
    const std::string& s;
    std::size_t i = 0;

    [[noreturn]] void falla(const std::string& motivo) const {
        throw std::runtime_error("JSON invalido cerca del caracter " + std::to_string(i) + ": " + motivo);
    }

    void espacios() {
        while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) {
            ++i;
        }
    }

    bool sigue(char c) {
        espacios();
        return i < s.size() && s[i] == c;
    }

    void esperar(char c) {
        espacios();
        if (i >= s.size() || s[i] != c) {
            falla(std::string("se esperaba ") + c);
        }
        ++i;
    }

    Json valor() {
        espacios();
        if (i >= s.size()) {
            falla("termino antes de tiempo");
        }
        Json v;
        char c = s[i];
        if (c == '{') {
            ++i;
            v.tipo = Json::Tipo::Objeto;
            if (sigue('}')) {
                ++i;
                return v;
            }
            while (true) {
                if (!sigue('"')) {
                    falla("se esperaba una clave");
                }
                v.claves.push_back(cadena());
                esperar(':');
                v.valores.push_back(valor());
                if (sigue(',')) {
                    ++i;
                    continue;
                }
                esperar('}');
                return v;
            }
        }
        if (c == '[') {
            ++i;
            v.tipo = Json::Tipo::Lista;
            if (sigue(']')) {
                ++i;
                return v;
            }
            while (true) {
                v.lista.push_back(valor());
                if (sigue(',')) {
                    ++i;
                    continue;
                }
                esperar(']');
                return v;
            }
        }
        if (c == '"') {
            v.tipo = Json::Tipo::Texto;
            v.texto = cadena();
        } else if (s.compare(i, 4, "true") == 0) {
            i += 4;
            v.tipo = Json::Tipo::Booleano;
        } else if (s.compare(i, 5, "false") == 0) {
            i += 5;
            v.tipo = Json::Tipo::Booleano;
        } else if (s.compare(i, 4, "null") == 0) {
            i += 4;
        } else {
            std::size_t inicio = i;
            while (i < s.size() && (std::isdigit(static_cast<unsigned char>(s[i])) || s[i] == '-' || s[i] == '+' || s[i] == '.' || s[i] == 'e' || s[i] == 'E')) {
                ++i;
            }
            if (inicio == i) {
                falla("valor desconocido");
            }
            v.tipo = Json::Tipo::Numero;
            v.numero = std::stod(s.substr(inicio, i - inicio));
        }
        return v;
    }

    static void agregar_utf8(std::string& destino, unsigned codigo) {
        if (codigo < 0x80) {
            destino += static_cast<char>(codigo);
        } else if (codigo < 0x800) {
            destino += static_cast<char>(0xC0 | (codigo >> 6));
            destino += static_cast<char>(0x80 | (codigo & 0x3F));
        } else {
            destino += static_cast<char>(0xE0 | (codigo >> 12));
            destino += static_cast<char>(0x80 | ((codigo >> 6) & 0x3F));
            destino += static_cast<char>(0x80 | (codigo & 0x3F));
        }
    }

    std::string cadena() {
        ++i;
        std::string resultado;
        while (i < s.size()) {
            char c = s[i++];
            if (c == '"') {
                return resultado;
            }
            if (c != '\\') {
                resultado += c;
                continue;
            }
            if (i >= s.size()) {
                break;
            }
            char e = s[i++];
            if (e == 'u') {
                if (i + 4 > s.size()) {
                    falla("escape incompleto");
                }
                agregar_utf8(resultado, static_cast<unsigned>(std::stoul(s.substr(i, 4), nullptr, 16)));
                i += 4;
            } else if (e == 'n' || e == 't' || e == 'r') {
                resultado += ' ';
            } else {
                resultado += e;
            }
        }
        falla("texto sin cerrar");
    }
};

const double RADIO_TIERRA = 6371000.0;
const double PI = 3.14159265358979323846;

double distancia_metros(double lat1, double lon1, double lat2, double lon2) {
    double a1 = lat1 * PI / 180;
    double a2 = lat2 * PI / 180;
    double dlat = (lat2 - lat1) * PI / 180;
    double dlon = (lon2 - lon1) * PI / 180;
    double h = std::sin(dlat / 2) * std::sin(dlat / 2) + std::cos(a1) * std::cos(a2) * std::sin(dlon / 2) * std::sin(dlon / 2);
    return 2 * RADIO_TIERRA * std::asin(std::sqrt(h));
}

struct Punto {
    double lat;
    double lon;
};

struct Via {
    std::vector<long long> nodos;
    std::string nombre;
    std::string tipo;
    std::string sentido;
    int carriles;
};

struct Tramo {
    long long origen;
    long long destino;
    double metros;
    bool un_sentido;
    long long capacidad;
    std::string nombre;
};

struct Lugar {
    std::string nombre;
    std::string tipo;
    double lat;
    double lon;
};

std::string limpiar_nombre(std::string texto) {
    for (char& c : texto) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            c = ' ';
        }
    }
    std::string resultado;
    for (char c : texto) {
        if (c == ' ' && (resultado.empty() || resultado.back() == ' ')) {
            continue;
        }
        resultado += c;
    }
    while (!resultado.empty() && resultado.back() == ' ') {
        resultado.pop_back();
    }
    return resultado;
}

long long capacidad_por_carril(const std::string& tipo) {
    std::string base = tipo.substr(0, tipo.find("_link"));
    if (base == "motorway") return 2000;
    if (base == "trunk") return 1800;
    if (base == "primary") return 1600;
    if (base == "secondary") return 1200;
    if (base == "tertiary") return 1000;
    if (base == "residential" || base == "unclassified") return 600;
    return 400;
}

int carriles_por_defecto(const std::string& tipo) {
    std::string base = tipo.substr(0, tipo.find("_link"));
    if (base == "motorway" || base == "trunk") return 3;
    if (base == "primary" || base == "secondary") return 2;
    return 1;
}

std::vector<std::vector<int>> componentes_fuertes(int n, const std::vector<std::vector<int>>& salida) {
    std::vector<std::vector<int>> entrada(n);
    for (int u = 0; u < n; ++u) {
        for (int v : salida[u]) {
            entrada[v].push_back(u);
        }
    }
    std::vector<int> orden;
    std::vector<bool> visto(n, false);
    for (int inicio = 0; inicio < n; ++inicio) {
        if (visto[inicio]) {
            continue;
        }
        std::vector<std::pair<int, std::size_t>> pila = {{inicio, 0}};
        visto[inicio] = true;
        while (!pila.empty()) {
            auto& [u, k] = pila.back();
            if (k < salida[u].size()) {
                int v = salida[u][k++];
                if (!visto[v]) {
                    visto[v] = true;
                    pila.push_back({v, 0});
                }
            } else {
                orden.push_back(u);
                pila.pop_back();
            }
        }
    }
    std::vector<int> componente(n, -1);
    std::vector<std::vector<int>> grupos;
    for (auto it = orden.rbegin(); it != orden.rend(); ++it) {
        if (componente[*it] != -1) {
            continue;
        }
        int id = static_cast<int>(grupos.size());
        grupos.emplace_back();
        std::vector<int> pila = {*it};
        componente[*it] = id;
        while (!pila.empty()) {
            int u = pila.back();
            pila.pop_back();
            grupos[id].push_back(u);
            for (int v : entrada[u]) {
                if (componente[v] == -1) {
                    componente[v] = id;
                    pila.push_back(v);
                }
            }
        }
    }
    return grupos;
}

void copiar_si_falta(const std::string& origen, const std::string& destino) {
    if (std::filesystem::exists(origen) && !std::filesystem::exists(destino)) {
        std::filesystem::copy_file(origen, destino);
        std::cout << "  Copie " << origen << " (dato de muestra, no viene de OpenStreetMap)\n";
    }
}

}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cout << "Uso: osm_a_csv archivo_de_overpass.json [carpeta_destino]\n"
                  << "  Convierte la exportacion de overpass-turbo a nodos.csv, calles.csv y capacidades.csv.\n";
        return 1;
    }
    std::string entrada = argv[1];
    std::string carpeta = argc > 2 ? argv[2] : "datos_osm";
    std::ifstream archivo(entrada, std::ios::binary);
    if (!archivo) {
        std::cout << "No pude abrir " << entrada << '\n';
        return 1;
    }
    std::ostringstream contenido;
    contenido << archivo.rdbuf();
    std::string texto = contenido.str();
    std::cout << "Leyendo " << entrada << " (" << texto.size() / 1024 << " KB)...\n";

    Json raiz;
    try {
        raiz = LectorJson(texto).leer();
    } catch (const std::exception& e) {
        std::cout << "No es un JSON de Overpass valido: " << e.what() << '\n';
        return 1;
    }
    const Json* elementos = raiz.campo("elements");
    const Json* figuras = raiz.campo("features");
    bool es_geojson = elementos == nullptr && figuras != nullptr && figuras->tipo == Json::Tipo::Lista;
    if (!es_geojson && (elementos == nullptr || elementos->tipo != Json::Tipo::Lista)) {
        std::cout << "El archivo no es una exportacion de Overpass (no tiene \"elements\" ni \"features\").\n";
        return 1;
    }

    std::unordered_map<long long, Punto> puntos;
    std::vector<Via> vias;
    std::vector<Lugar> lugares;
    std::map<std::pair<long long, long long>, long long> por_coordenada;
    auto id_de_coordenada = [&](double lon, double lat) {
        std::pair<long long, long long> clave = {std::llround(lat * 1e7), std::llround(lon * 1e7)};
        auto it = por_coordenada.find(clave);
        if (it != por_coordenada.end()) {
            return it->second;
        }
        long long nuevo = static_cast<long long>(por_coordenada.size()) + 1;
        por_coordenada[clave] = nuevo;
        puntos[nuevo] = {lat, lon};
        return nuevo;
    };
    auto agregar_via = [&](const Json& e, const std::vector<long long>& nodos) {
        Via v;
        v.nodos = nodos;
        v.nombre = limpiar_nombre(e.etiqueta("name"));
        if (v.nombre.empty()) {
            v.nombre = limpiar_nombre(e.etiqueta("ref"));
        }
        v.tipo = e.etiqueta("highway");
        v.sentido = e.etiqueta("oneway");
        if (e.etiqueta("junction") == "roundabout" && v.sentido.empty()) {
            v.sentido = "yes";
        }
        try {
            v.carriles = std::max(1, std::stoi(e.etiqueta("lanes")));
        } catch (const std::exception&) {
            v.carriles = carriles_por_defecto(v.tipo);
        }
        vias.push_back(v);
    };
    if (es_geojson) {
        for (const Json& f : figuras->lista) {
            const Json* geometria = f.campo("geometry");
            if (geometria == nullptr) {
                continue;
            }
            const Json* tipo = geometria->campo("type");
            const Json* coordenadas = geometria->campo("coordinates");
            if (tipo == nullptr || coordenadas == nullptr) {
                continue;
            }
            if (tipo->texto == "Point" && coordenadas->lista.size() >= 2) {
                std::string amenidad = f.etiqueta("amenity");
                if (!amenidad.empty()) {
                    std::string nombre = limpiar_nombre(f.etiqueta("name"));
                    lugares.push_back({nombre.empty() ? amenidad + " sin nombre" : nombre, amenidad, coordenadas->lista[1].numero, coordenadas->lista[0].numero});
                }
                continue;
            }
            if (f.etiqueta("highway").empty()) {
                continue;
            }
            std::vector<const Json*> lineas;
            if (tipo->texto == "LineString") {
                lineas.push_back(coordenadas);
            } else if (tipo->texto == "MultiLineString") {
                for (const Json& l : coordenadas->lista) {
                    lineas.push_back(&l);
                }
            }
            for (const Json* linea : lineas) {
                std::vector<long long> nodos;
                for (const Json& c : linea->lista) {
                    if (c.lista.size() >= 2) {
                        nodos.push_back(id_de_coordenada(c.lista[0].numero, c.lista[1].numero));
                    }
                }
                if (nodos.size() >= 2) {
                    agregar_via(f, nodos);
                }
            }
        }
    }
    static const Json vacia;
    for (const Json& e : es_geojson ? vacia.lista : elementos->lista) {
        const Json* tipo = e.campo("type");
        const Json* id = e.campo("id");
        if (tipo == nullptr || id == nullptr) {
            continue;
        }
        if (tipo->texto == "node") {
            const Json* lat = e.campo("lat");
            const Json* lon = e.campo("lon");
            if (lat == nullptr || lon == nullptr) {
                continue;
            }
            puntos[static_cast<long long>(id->numero)] = {lat->numero, lon->numero};
            std::string amenidad = e.etiqueta("amenity");
            if (!amenidad.empty()) {
                std::string nombre = limpiar_nombre(e.etiqueta("name"));
                lugares.push_back({nombre.empty() ? amenidad + " sin nombre" : nombre, amenidad, lat->numero, lon->numero});
            }
        } else if (tipo->texto == "way") {
            std::string via = e.etiqueta("highway");
            const Json* nodos = e.campo("nodes");
            if (via.empty() || nodos == nullptr || nodos->lista.size() < 2) {
                continue;
            }
            Via v;
            for (const Json& n : nodos->lista) {
                v.nodos.push_back(static_cast<long long>(n.numero));
            }
            v.nombre = limpiar_nombre(e.etiqueta("name"));
            if (v.nombre.empty()) {
                v.nombre = limpiar_nombre(e.etiqueta("ref"));
            }
            v.tipo = via;
            v.sentido = e.etiqueta("oneway");
            if (e.etiqueta("junction") == "roundabout" && v.sentido.empty()) {
                v.sentido = "yes";
            }
            try {
                v.carriles = std::max(1, std::stoi(e.etiqueta("lanes")));
            } catch (const std::exception&) {
                v.carriles = carriles_por_defecto(via);
            }
            vias.push_back(v);
        }
    }
    if (vias.empty()) {
        std::cout << "No encontre calles (ways con highway). Revisa la consulta de Overpass.\n";
        return 1;
    }

    std::unordered_map<long long, int> usos;
    for (const Via& v : vias) {
        for (std::size_t k = 0; k < v.nodos.size(); ++k) {
            usos[v.nodos[k]] += (k == 0 || k + 1 == v.nodos.size()) ? 2 : 1;
        }
    }
    std::vector<Tramo> tramos;
    std::unordered_map<long long, std::set<std::string>> nombres_cruce;
    for (const Via& v : vias) {
        bool sentido = v.sentido == "yes" || v.sentido == "1" || v.sentido == "true";
        bool contrario = v.sentido == "-1";
        long long capacidad = capacidad_por_carril(v.tipo) * v.carriles;
        long long inicio = v.nodos[0];
        double metros = 0;
        bool completo = puntos.count(inicio) > 0;
        for (std::size_t k = 1; k < v.nodos.size(); ++k) {
            long long a = v.nodos[k - 1];
            long long b = v.nodos[k];
            if (puntos.count(a) && puntos.count(b)) {
                metros += distancia_metros(puntos[a].lat, puntos[a].lon, puntos[b].lat, puntos[b].lon);
            } else {
                completo = false;
            }
            if (usos[b] >= 2 || k + 1 == v.nodos.size()) {
                if (completo && inicio != b && metros > 0) {
                    if (contrario) {
                        tramos.push_back({b, inicio, metros, true, capacidad, v.nombre});
                    } else {
                        tramos.push_back({inicio, b, metros, sentido || contrario, capacidad, v.nombre});
                    }
                    if (!v.nombre.empty()) {
                        nombres_cruce[inicio].insert(v.nombre);
                        nombres_cruce[b].insert(v.nombre);
                    }
                }
                inicio = b;
                metros = 0;
                completo = puntos.count(b) > 0;
            }
        }
    }

    std::unordered_map<long long, int> indice;
    std::vector<long long> osm;
    auto indice_de = [&](long long id) {
        auto it = indice.find(id);
        if (it != indice.end()) {
            return it->second;
        }
        int nuevo = static_cast<int>(osm.size());
        indice[id] = nuevo;
        osm.push_back(id);
        return nuevo;
    };
    std::vector<std::vector<int>> salida;
    for (const Tramo& t : tramos) {
        int a = indice_de(t.origen);
        int b = indice_de(t.destino);
        salida.resize(osm.size());
        salida[a].push_back(b);
        if (!t.un_sentido) {
            salida[b].push_back(a);
        }
    }
    salida.resize(osm.size());
    std::vector<std::vector<int>> grupos = componentes_fuertes(static_cast<int>(osm.size()), salida);
    std::size_t mayor = 0;
    for (std::size_t g = 1; g < grupos.size(); ++g) {
        if (grupos[g].size() > grupos[mayor].size()) {
            mayor = g;
        }
    }
    std::set<long long> conservados;
    for (int i : grupos[mayor]) {
        conservados.insert(osm[i]);
    }

    double centro_lat = 0;
    double centro_lon = 0;
    for (long long id : conservados) {
        centro_lat += puntos[id].lat;
        centro_lon += puntos[id].lon;
    }
    centro_lat /= static_cast<double>(conservados.size());
    centro_lon /= static_cast<double>(conservados.size());
    std::vector<long long> ordenados(conservados.begin(), conservados.end());
    std::sort(ordenados.begin(), ordenados.end(), [&](long long a, long long b) {
        return distancia_metros(centro_lat, centro_lon, puntos[a].lat, puntos[a].lon) <
               distancia_metros(centro_lat, centro_lon, puntos[b].lat, puntos[b].lon);
    });
    std::unordered_map<long long, int> nuevo_id;
    for (std::size_t i = 0; i < ordenados.size(); ++i) {
        nuevo_id[ordenados[i]] = static_cast<int>(i + 1);
    }

    std::filesystem::create_directories(carpeta);
    std::map<std::string, int> repetidos;
    std::ofstream nodos(carpeta + "/nodos.csv");
    nodos << "ID,Latitud,Longitud,Nombre,OSM_ID\n" << std::fixed << std::setprecision(7);
    for (long long id : ordenados) {
        std::string nombre;
        const auto& calles = nombres_cruce[id];
        if (calles.empty()) {
            nombre = "Cruce " + std::to_string(nuevo_id[id]);
        } else if (calles.size() == 1) {
            nombre = *calles.begin();
        } else {
            auto it = calles.begin();
            nombre = *it + " y " + *std::next(it);
        }
        int veces = ++repetidos[nombre];
        if (veces > 1) {
            nombre += " #" + std::to_string(veces);
        }
        nodos << nuevo_id[id] << ',' << puntos[id].lat << ',' << puntos[id].lon << ',' << nombre << ',' << id << '\n';
    }

    std::ofstream calles(carpeta + "/calles.csv");
    std::ofstream capacidades(carpeta + "/capacidades.csv");
    calles << "Origen_ID,Destino_ID,Distancia_Metros,Es_Un_Sentido\n" << std::fixed << std::setprecision(1);
    capacidades << "Origen_ID,Destino_ID,Capacidad_Autos_Hora\n";
    std::size_t total_calles = 0;
    double total_metros = 0;
    for (const Tramo& t : tramos) {
        if (!conservados.count(t.origen) || !conservados.count(t.destino)) {
            continue;
        }
        int a = nuevo_id[t.origen];
        int b = nuevo_id[t.destino];
        calles << a << ',' << b << ',' << t.metros << ',' << (t.un_sentido ? "True" : "False") << '\n';
        capacidades << a << ',' << b << ',' << t.capacidad << '\n';
        if (!t.un_sentido) {
            capacidades << b << ',' << a << ',' << t.capacidad << '\n';
        }
        ++total_calles;
        total_metros += t.metros;
    }

    std::ofstream archivo_puntos(carpeta + "/puntos.csv");
    archivo_puntos << "Nombre,Tipo,ID_Cercano,Distancia_Metros\n" << std::fixed << std::setprecision(0);
    std::map<std::string, std::vector<int>> por_tipo;
    for (const Lugar& l : lugares) {
        long long cercano = ordenados.front();
        double mejor = distancia_metros(l.lat, l.lon, puntos[cercano].lat, puntos[cercano].lon);
        for (long long id : ordenados) {
            double d = distancia_metros(l.lat, l.lon, puntos[id].lat, puntos[id].lon);
            if (d < mejor) {
                mejor = d;
                cercano = id;
            }
        }
        archivo_puntos << l.nombre << ',' << l.tipo << ',' << nuevo_id[cercano] << ',' << mejor << '\n';
        auto& lista = por_tipo[l.tipo];
        if (std::find(lista.begin(), lista.end(), nuevo_id[cercano]) == lista.end()) {
            lista.push_back(nuevo_id[cercano]);
        }
    }

    std::filesystem::path base = std::filesystem::path(entrada).parent_path();
    std::string muestra = (base.empty() ? std::string(".") : base.string()) + "/datos";
    if (!std::filesystem::exists(muestra)) {
        muestra = "datos";
    }
    copiar_si_falta(muestra + "/obras.csv", carpeta + "/obras.csv");
    copiar_si_falta(muestra + "/suministros.csv", carpeta + "/suministros.csv");
    copiar_si_falta(muestra + "/traffic_logs.txt", carpeta + "/traffic_logs.txt");
    if (!std::filesystem::exists(carpeta + "/traffic_logs.txt")) {
        copiar_si_falta(muestra + "/traffic_sample.txt", carpeta + "/traffic_sample.txt");
    }

    std::cout << std::fixed << std::setprecision(1)
              << "Listo en " << carpeta << "/\n"
              << "  " << ordenados.size() << " intersecciones (de " << osm.size() << " encontradas; se conserva la red mas grande donde se puede ir y volver)\n"
              << "  " << total_calles << " calles, " << total_metros / 1000 << " km en total\n"
              << "  " << lugares.size() << " lugares de interes en puntos.csv\n";
    for (const auto& [tipo, ids] : por_tipo) {
        std::cout << "  IDs cercanos a " << tipo << ": ";
        for (std::size_t i = 0; i < ids.size() && i < 15; ++i) {
            std::cout << (i ? "," : "") << ids[i];
        }
        std::cout << '\n';
    }
    std::cout << "Ahora corre: ./urban_os " << carpeta << '\n';
    return 0;
}
