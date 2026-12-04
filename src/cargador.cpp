#include "cargador.hpp"

#include <cctype>
#include <fstream>
#include <sstream>

namespace {

std::string recortar(const std::string& texto) {
    std::size_t inicio = 0;
    std::size_t fin = texto.size();
    while (inicio < fin && std::isspace(static_cast<unsigned char>(texto[inicio]))) {
        ++inicio;
    }
    while (fin > inicio && std::isspace(static_cast<unsigned char>(texto[fin - 1]))) {
        --fin;
    }
    return texto.substr(inicio, fin - inicio);
}

std::vector<std::string> partir(const std::string& linea) {
    std::vector<std::string> partes;
    std::string actual;
    for (char c : linea) {
        if (c == ',') {
            partes.push_back(recortar(actual));
            actual.clear();
        } else {
            actual += c;
        }
    }
    partes.push_back(recortar(actual));
    return partes;
}

bool existe(const std::string& ruta) {
    std::ifstream archivo(ruta);
    return archivo.good();
}

std::string ruta_en(const std::string& carpeta, const std::string& nombre) {
    return carpeta + "/" + nombre;
}

struct TablaCsv {
    std::string archivo;
    std::vector<std::string> columnas;
    std::vector<std::vector<std::string>> filas;
    std::vector<int> lineas;

    std::size_t columna(const std::string& nombre) const {
        for (std::size_t i = 0; i < columnas.size(); ++i) {
            if (columnas[i] == nombre) {
                return i;
            }
        }
        throw ErrorDatos(archivo + ": falta la columna " + nombre);
    }

    std::string celda(std::size_t fila, std::size_t col) const {
        if (col >= filas[fila].size()) {
            throw ErrorDatos(archivo + ", linea " + std::to_string(lineas[fila]) + ": faltan columnas");
        }
        return filas[fila][col];
    }

    std::string donde(std::size_t fila) const {
        return archivo + ", linea " + std::to_string(lineas[fila]);
    }

    int entero(std::size_t fila, std::size_t col) const {
        std::string valor = celda(fila, col);
        try {
            std::size_t usado = 0;
            int numero = std::stoi(valor, &usado);
            if (usado == valor.size()) {
                return numero;
            }
        } catch (const std::exception&) {
        }
        throw ErrorDatos(donde(fila) + ": \"" + valor + "\" no es un numero entero");
    }

    long long entero_largo(std::size_t fila, std::size_t col) const {
        std::string valor = celda(fila, col);
        try {
            std::size_t usado = 0;
            long long numero = std::stoll(valor, &usado);
            if (usado == valor.size()) {
                return numero;
            }
        } catch (const std::exception&) {
        }
        throw ErrorDatos(donde(fila) + ": \"" + valor + "\" no es un numero entero");
    }

    double real(std::size_t fila, std::size_t col) const {
        std::string valor = celda(fila, col);
        try {
            std::size_t usado = 0;
            double numero = std::stod(valor, &usado);
            if (usado == valor.size()) {
                return numero;
            }
        } catch (const std::exception&) {
        }
        throw ErrorDatos(donde(fila) + ": \"" + valor + "\" no es un numero");
    }
};

TablaCsv leer_csv(const std::string& ruta) {
    std::ifstream archivo(ruta);
    if (!archivo) {
        throw ErrorDatos("No pude abrir " + ruta);
    }
    TablaCsv tabla;
    tabla.archivo = ruta;
    std::string linea;
    int numero = 0;
    while (std::getline(archivo, linea)) {
        ++numero;
        if (numero == 1 && linea.rfind("\xEF\xBB\xBF", 0) == 0) {
            linea = linea.substr(3);
        }
        if (recortar(linea).empty()) {
            continue;
        }
        if (tabla.columnas.empty()) {
            tabla.columnas = partir(linea);
            continue;
        }
        tabla.filas.push_back(partir(linea));
        tabla.lineas.push_back(numero);
    }
    return tabla;
}

bool es_verdadero(std::string valor) {
    for (char& c : valor) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return valor == "true";
}

struct Json {
    enum class Tipo { Nulo, Booleano, Numero, Texto, Lista, Objeto };
    Tipo tipo = Tipo::Nulo;
    bool booleano = false;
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
};

class LectorJson {
public:
    LectorJson(const std::string& texto, const std::string& archivo) : s(texto), archivo(archivo) {}

    Json leer() {
        Json resultado = valor();
        espacios();
        if (i != s.size()) {
            falla("sobra texto al final");
        }
        return resultado;
    }

private:
    const std::string& s;
    std::string archivo;
    std::size_t i = 0;

    [[noreturn]] void falla(const std::string& motivo) const {
        throw ErrorDatos(archivo + ": JSON invalido cerca del caracter " + std::to_string(i) + " (" + motivo + ")");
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
        char c = s[i];
        if (c == '{') {
            return objeto();
        }
        if (c == '[') {
            return lista();
        }
        Json v;
        if (c == '"') {
            v.tipo = Json::Tipo::Texto;
            v.texto = cadena();
        } else if (s.compare(i, 4, "true") == 0) {
            i += 4;
            v.tipo = Json::Tipo::Booleano;
            v.booleano = true;
        } else if (s.compare(i, 5, "false") == 0) {
            i += 5;
            v.tipo = Json::Tipo::Booleano;
        } else if (s.compare(i, 4, "null") == 0) {
            i += 4;
        } else {
            v = numero();
        }
        return v;
    }

    Json objeto() {
        esperar('{');
        Json v;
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

    Json lista() {
        esperar('[');
        Json v;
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

    unsigned hexadecimal() {
        if (i + 4 > s.size()) {
            falla("escape \\u incompleto");
        }
        unsigned codigo = 0;
        for (int k = 0; k < 4; ++k) {
            char c = s[i++];
            codigo *= 16;
            if (c >= '0' && c <= '9') {
                codigo += static_cast<unsigned>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                codigo += static_cast<unsigned>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                codigo += static_cast<unsigned>(c - 'A' + 10);
            } else {
                falla("escape \\u invalido");
            }
        }
        return codigo;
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
            switch (e) {
                case '"': resultado += '"'; break;
                case '\\': resultado += '\\'; break;
                case '/': resultado += '/'; break;
                case 'b': resultado += '\b'; break;
                case 'f': resultado += '\f'; break;
                case 'n': resultado += '\n'; break;
                case 'r': resultado += '\r'; break;
                case 't': resultado += '\t'; break;
                case 'u': agregar_utf8(resultado, hexadecimal()); break;
                default: falla("escape desconocido");
            }
        }
        falla("texto sin cerrar");
    }

    Json numero() {
        std::size_t inicio = i;
        while (i < s.size() && (std::isdigit(static_cast<unsigned char>(s[i])) || s[i] == '-' || s[i] == '+' || s[i] == '.' || s[i] == 'e' || s[i] == 'E')) {
            ++i;
        }
        if (inicio == i) {
            falla("valor desconocido");
        }
        Json v;
        v.tipo = Json::Tipo::Numero;
        try {
            v.numero = std::stod(s.substr(inicio, i - inicio));
        } catch (const std::exception&) {
            falla("numero invalido");
        }
        return v;
    }
};

const Json& campo(const Json& objeto, const std::string& nombre, const std::string& archivo) {
    const Json* valor = objeto.campo(nombre);
    if (valor == nullptr) {
        throw ErrorDatos(archivo + ": falta el campo \"" + nombre + "\"");
    }
    return *valor;
}

double numero(const Json& objeto, const std::string& nombre, const std::string& archivo) {
    const Json& valor = campo(objeto, nombre, archivo);
    if (valor.tipo != Json::Tipo::Numero) {
        throw ErrorDatos(archivo + ": el campo \"" + nombre + "\" debe ser un numero");
    }
    return valor.numero;
}

std::string texto(const Json& objeto, const std::string& nombre, const std::string& archivo) {
    const Json& valor = campo(objeto, nombre, archivo);
    if (valor.tipo != Json::Tipo::Texto) {
        throw ErrorDatos(archivo + ": el campo \"" + nombre + "\" debe ser texto");
    }
    return valor.texto;
}

bool booleano(const Json& objeto, const std::string& nombre, const std::string& archivo) {
    const Json& valor = campo(objeto, nombre, archivo);
    if (valor.tipo == Json::Tipo::Booleano) {
        return valor.booleano;
    }
    return valor.tipo == Json::Tipo::Numero && valor.numero != 0;
}

const std::vector<Json>& lista(const Json& raiz, const std::string& nombre, const std::string& archivo, bool obligatoria) {
    static const std::vector<Json> vacia;
    const Json* valor = raiz.campo(nombre);
    if (valor == nullptr) {
        if (obligatoria) {
            throw ErrorDatos(archivo + ": falta la lista \"" + nombre + "\"");
        }
        return vacia;
    }
    if (valor->tipo != Json::Tipo::Lista) {
        throw ErrorDatos(archivo + ": \"" + nombre + "\" debe ser una lista");
    }
    return valor->lista;
}

void leer_logs(const std::string& carpeta, Datos& datos) {
    for (const char* nombre : {"traffic_logs.txt", "traffic_sample.txt"}) {
        std::ifstream archivo(ruta_en(carpeta, nombre), std::ios::binary);
        if (!archivo) {
            continue;
        }
        std::ostringstream contenido;
        contenido << archivo.rdbuf();
        datos.logs = recortar(contenido.str());
        datos.archivo_logs = nombre;
        return;
    }
}

std::vector<int> ids_de(const std::vector<Lugar>& lugares) {
    std::vector<int> ids;
    ids.reserve(lugares.size());
    for (const Lugar& lugar : lugares) {
        ids.push_back(lugar.id);
    }
    return ids;
}

}

Grafo construir_grafo(const std::vector<int>& ids, const std::vector<Calle>& calles) {
    Grafo grafo;
    grafo.reserve(ids.size());
    for (int id : ids) {
        grafo[id];
    }
    for (const Calle& calle : calles) {
        grafo[calle.origen].push_back({calle.destino, calle.distancia});
        if (calle.un_sentido) {
            grafo[calle.destino];
        } else {
            grafo[calle.destino].push_back({calle.origen, calle.distancia});
        }
    }
    return grafo;
}

Datos cargar_desde_csv(const std::string& carpeta) {
    Datos datos;
    TablaCsv nodos = leer_csv(ruta_en(carpeta, "nodos.csv"));
    std::size_t id = nodos.columna("ID");
    std::size_t lat = nodos.columna("Latitud");
    std::size_t lon = nodos.columna("Longitud");
    std::size_t nombre = nodos.columna("Nombre");
    for (std::size_t f = 0; f < nodos.filas.size(); ++f) {
        datos.lugares.push_back({nodos.entero(f, id), nodos.real(f, lat), nodos.real(f, lon), nodos.celda(f, nombre)});
    }
    TablaCsv calles = leer_csv(ruta_en(carpeta, "calles.csv"));
    std::size_t origen = calles.columna("Origen_ID");
    std::size_t destino = calles.columna("Destino_ID");
    std::size_t distancia = calles.columna("Distancia_Metros");
    std::size_t sentido = calles.columna("Es_Un_Sentido");
    for (std::size_t f = 0; f < calles.filas.size(); ++f) {
        datos.calles.push_back({calles.entero(f, origen), calles.entero(f, destino), calles.real(f, distancia), es_verdadero(calles.celda(f, sentido))});
    }
    std::string ruta = ruta_en(carpeta, "capacidades.csv");
    if (existe(ruta)) {
        TablaCsv tabla = leer_csv(ruta);
        std::size_t o = tabla.columna("Origen_ID");
        std::size_t d = tabla.columna("Destino_ID");
        std::size_t c = tabla.columna("Capacidad_Autos_Hora");
        for (std::size_t f = 0; f < tabla.filas.size(); ++f) {
            datos.capacidades.push_back({tabla.entero(f, o), tabla.entero(f, d), tabla.entero_largo(f, c)});
        }
    }
    ruta = ruta_en(carpeta, "obras.csv");
    if (existe(ruta)) {
        TablaCsv tabla = leer_csv(ruta);
        std::size_t o = tabla.columna("Origen_ID");
        std::size_t d = tabla.columna("Destino_ID");
        std::size_t t = tabla.columna("Duracion_Dias");
        for (std::size_t f = 0; f < tabla.filas.size(); ++f) {
            datos.obras.push_back({tabla.entero(f, o), tabla.entero(f, d), tabla.real(f, t)});
        }
    }
    ruta = ruta_en(carpeta, "suministros.csv");
    if (existe(ruta)) {
        TablaCsv tabla = leer_csv(ruta);
        std::size_t n = tabla.columna("Nombre");
        std::size_t p = tabla.columna("Peso");
        std::size_t v = tabla.columna("Valor");
        for (std::size_t f = 0; f < tabla.filas.size(); ++f) {
            datos.suministros.push_back({tabla.celda(f, n), tabla.entero(f, p), tabla.entero(f, v)});
        }
    }
    return datos;
}

Datos cargar_desde_json(const std::string& ruta) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        throw ErrorDatos("No pude abrir " + ruta);
    }
    std::ostringstream contenido;
    contenido << archivo.rdbuf();
    std::string texto_json = contenido.str();
    Json raiz = LectorJson(texto_json, ruta).leer();
    Datos datos;
    for (const Json& n : lista(raiz, "nodos", ruta, true)) {
        datos.lugares.push_back({static_cast<int>(numero(n, "id", ruta)), numero(n, "lat", ruta), numero(n, "lon", ruta), texto(n, "nombre", ruta)});
    }
    for (const Json& c : lista(raiz, "calles", ruta, true)) {
        datos.calles.push_back({static_cast<int>(numero(c, "origen", ruta)), static_cast<int>(numero(c, "destino", ruta)), numero(c, "distancia", ruta), booleano(c, "un_sentido", ruta)});
    }
    for (const Json& c : lista(raiz, "capacidades", ruta, false)) {
        datos.capacidades.push_back({static_cast<int>(numero(c, "origen", ruta)), static_cast<int>(numero(c, "destino", ruta)), static_cast<long long>(numero(c, "capacidad", ruta))});
    }
    for (const Json& o : lista(raiz, "obras", ruta, false)) {
        datos.obras.push_back({static_cast<int>(numero(o, "origen", ruta)), static_cast<int>(numero(o, "destino", ruta)), numero(o, "duracion", ruta)});
    }
    for (const Json& s : lista(raiz, "suministros", ruta, false)) {
        datos.suministros.push_back({texto(s, "nombre", ruta), static_cast<int>(numero(s, "peso", ruta)), static_cast<int>(numero(s, "valor", ruta))});
    }
    return datos;
}

Datos cargar_datos(const std::string& carpeta) {
    Datos datos;
    std::string ruta_json = ruta_en(carpeta, "sample_data.json");
    if (existe(ruta_en(carpeta, "nodos.csv"))) {
        datos = cargar_desde_csv(carpeta);
    } else if (existe(ruta_json)) {
        datos = cargar_desde_json(ruta_json);
    } else {
        throw ErrorDatos("No encontre nodos.csv ni sample_data.json en la carpeta \"" + carpeta + "\"");
    }
    leer_logs(carpeta, datos);
    datos.grafo = construir_grafo(ids_de(datos.lugares), datos.calles);
    return datos;
}
