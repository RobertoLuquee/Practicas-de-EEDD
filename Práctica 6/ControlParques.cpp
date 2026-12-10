//
// Created by Oier Universidad on 13/10/2026.
//

#include "ControlParques.h"
#include "MallaRegular.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>
#include <iomanip>
#include <chrono>
#include <set>
#include <iterator>

//ESTA FUNCIÓN ME HACE FALTA PORQUE SI NO NO ME LEE BIEN EL FICHERO POR LAS COMILLAS Y COMAS DENTRO DE ALGUNOS CAMPOS
std::vector<std::string> separarLinea(const std::string &linea, char separador)
{
    std::vector<std::string> campos;
    std::string campo = "";
    bool dentroComillas = false;

    for (unsigned int i = 0; i < linea.size(); i++)
    {
        if (linea[i] == '"')
        {
            // Dos comillas seguidas dentro de un campo son una comilla normal
            if (dentroComillas && i + 1 < linea.size() && linea[i + 1] == '"')
            {
                campo += '"';
                i++;
            }
            else
            {
                dentroComillas = !dentroComillas;
            }
        }
        else if (linea[i] == separador && !dentroComillas)
        {
            campos.push_back(campo);
            campo = "";
        }
        else
        {
            campo += linea[i];
        }
    }
    campos.push_back(campo);
    return campos;
}

// Pasa el texto del fichero de especies al enum TipoPlanta
TipoPlanta leerTipo(std::string tipo)
{
    std::replace(tipo.begin(), tipo.end(), '/', '_');

    if (tipo == "CONIFERA") return CONIFERA;
    if (tipo == "PALMACEA") return PALMACEA;
    if (tipo == "HERB_PERENNES") return HERB_PERENNES;
    if (tipo == "FRONDOSA") return FRONDOSA;
    if (tipo == "TAPIZANTE_TREPADORA") return TAPIZANTE_TREPADORA;
    if (tipo == "CACTACEA_SUCULENTA") return CACTACEA_SUCULENTA;
    if (tipo == "SUBTROPICAL_TROPICAL") return SUBTROPICAL_TROPICAL;
    if (tipo == "HERB_ANUAL") return HERB_ANUAL;
    if (tipo == "HERB_ANUALES") return HERB_ANUALES;
    return ARBUSTO;
}

ControlParques::ControlParques(const std::string &fichEspecies,
                               const std::string &fichParques,
                               const std::string &fichArboles,
                               const std::string &fichCajas)
: trees(150000, 0.65f)
{
    std::string linea;

    // 1. Leer el fichero de especies y guardarlas en el map varieties
    std::ifstream fEspecies(fichEspecies);
    if (!fEspecies.is_open())
        throw std::runtime_error("No se puede abrir: " + fichEspecies);

    std::getline(fEspecies, linea); // cabecera
    while (std::getline(fEspecies, linea))
    {
        if (!linea.empty() && linea.back() == '\r')
            linea.pop_back();
        if (linea.empty())
            continue;

        std::vector<std::string> campos = separarLinea(linea, ',');
        while (campos.size() < 4)
            campos.push_back("");

        auto resEsp = varieties.insert({campos[0], Especie(campos[0], campos[1], campos[2], leerTipo(campos[3]))});
    }
    fEspecies.close();

    // 2. Leo el fichero de parques y los guardo en el map parks
    std::ifstream fParques(fichParques);
    if (!fParques.is_open())
        throw std::runtime_error("No se puede abrir: " + fichParques);

    std::getline(fParques, linea); // cabecera
    while (std::getline(fParques, linea))
    {
        if (!linea.empty() && linea.back() == '\r')
            linea.pop_back();
        if (linea.empty())
            continue;

        std::vector<std::string> campos = separarLinea(linea, ',');
        if (campos.size() < 2)
            continue;

        int cod = std::stoi(campos[0]);
        auto resParq = parks.insert({cod, Parque(cod, campos[1])});
    }
    fParques.close();

    // 3. Leo los arboles, los guardo en la tabla hash y hago los enlaces directamente
    std::ifstream fArboles(fichArboles);
    if (!fArboles.is_open())
        throw std::runtime_error("No se puede abrir: " + fichArboles);

    float xMin = 1e9f, yMin = 1e9f, xMax = -1e9f, yMax = -1e9f;

    std::getline(fArboles, linea); // cabecera
    while (std::getline(fArboles, linea))
    {
        if (!linea.empty() && linea.back() == '\r')
            linea.pop_back();
        if (linea.empty())
            continue;

        std::vector<std::string> campos = separarLinea(linea, ';');
        while (campos.size() < 12)
            campos.push_back("");

        // Cambiar la coma decimal por punto
        for (int i = 6; i < 12; i++)
            std::replace(campos[i].begin(), campos[i].end(), ',', '.');

        double x = campos[6].empty() ? 0.0 : std::stod(campos[6]);
        double y = campos[7].empty() ? 0.0 : std::stod(campos[7]);

        if (x < xMin) xMin = static_cast<float>(x);
        if (x > xMax) xMax = static_cast<float>(x);
        if (y < yMin) yMin = static_cast<float>(y);
        if (y > yMax) yMax = static_cast<float>(y);

        Arbol arbol(
            campos[0],
            campos[1].empty() ? 0 : std::stoi(campos[1]),
            campos[3],//5
            campos[2].empty() ? 0 : std::stoi(campos[2]),
            campos[5],//4
            campos[4].empty() ? 0 : std::stoi(campos[4]),
            campos[8],
            campos[9],
            UTM(campos[6].empty() ? 0.0 : std::stod(campos[6]),
                campos[7].empty() ? 0.0 : std::stod(campos[7])),
            campos[10].empty() ? -1.0f : std::stof(campos[10]),
            campos[11].empty() ? -1.0f : std::stof(campos[11])
        );

        // Enlace arbol -> especie buscando directamente en varieties
        std::map<std::string, Especie>::iterator itEspecie = varieties.find(campos[8]);
        if (itEspecie != varieties.end())
            arbol.setEspecie(&(itEspecie->second));

        // Enlace arbol -> parque buscando directamente en parks
        std::map<int, Parque>::iterator itParque = parks.find(arbol.getNumParque());
        if (itParque != parks.end())
            arbol.setParque(&(itParque->second));

        // Insertamos en la tabla hash y recuperamos el puntero real almacenado
        unsigned long clave = djb2(campos[0].c_str());
        if (trees.insertar(clave, arbol))
        {
            idsArboles.push_back(campos[0]);//guardar el assetnum
            Arbol* arbolHash = trees.buscar(clave);

            // Enlace parque -> arbol
            if (itParque != parks.end())
                itParque->second.insertarArbol(arbolHash);

            // Multimap con clave el nombre comun
            treeName.insert(std::make_pair(arbolHash->getNbreComun(), arbolHash));
        }
    }
    fArboles.close();
    //creamos la malla y le metemos arboles
    // Se prueban valores entre 150 y 200: con 198 ninguna celda pasa de 500 árboles
    const int DIVISIONES_MALLA = 198;
    grid = MallaRegular<Arbol*>(xMin, yMin, xMax, yMax, DIVISIONES_MALLA);
    for (unsigned int i = 0; i < idsArboles.size(); ++i)
    {
        Arbol* arbolHash = trees.buscar(djb2(idsArboles[i].c_str()));
        if (arbolHash != nullptr)
        {
            grid.insertar(arbolHash->getX(), arbolHash->getY(), arbolHash);
        }
    }

    // Métrica de la malla con la configuración elegida
    std::cout << "MALLA REGULAR (" << DIVISIONES_MALLA << "x" << DIVISIONES_MALLA << " celdas)" << std::endl;
    std::cout << std::fixed << std::setprecision(2);
    std::cout << "\tEsquina mínima: (" << xMin << ", " << yMin << ")" << std::endl;
    std::cout << "\tEsquina máxima: (" << xMax << ", " << yMax << ")" << std::endl;
    std::cout << "\tMáximo de elementos por celda: " << grid.maxElementosPorCelda() << std::endl;
    std::cout << "\tPromedio de elementos por celda: " << grid.promedioElementosPorCelda() << std::endl;
    std::cout << std::defaultfloat << std::setprecision(6);

    // 4. Leo las cajas nido y las asocio al arbol mas cercano (< 100)
    std::ifstream fCajas(fichCajas);
    if (!fCajas.is_open())
        throw std::runtime_error("No se puede abrir: " + fichCajas);

    std::getline(fCajas, linea); // cabecera
    while (std::getline(fCajas, linea))
    {
        if (!linea.empty() && linea.back() == '\r')
            linea.pop_back();
        if (linea.empty())
            continue;

        std::vector<std::string> campos = separarLinea(linea, ';');
        if (campos.size() < 5)
            continue;

        std::replace(campos[3].begin(), campos[3].end(), ',', '.');
        std::replace(campos[4].begin(), campos[4].end(), ',', '.');

        UTM posCaja(campos[3].empty() ? 0.0 : std::stod(campos[3]),
                    campos[4].empty() ? 0.0 : std::stod(campos[4]));

        // El distrito viene como "01.CENTRO": quitamos el numero y el punto para quedarnos con "CENTRO"
        std::string distrito = campos[0];
        std::size_t punto = distrito.find('.');
        if (punto != std::string::npos)
            distrito = distrito.substr(punto + 1);

        CajaNido caja(distrito, campos[1], campos[2], posCaja, this);

        Arbol* masCercano = buscarArbolCercano(caja, 10.0f);
        if (masCercano != nullptr) {
            caja.setArbol(masCercano);
        }
        nests.push_back(caja);
    }
    fCajas.close();
    unsigned int cajasAsociadas = contarCajasEnArbol();
    unsigned int cajasSinAsociar = nests.size() - cajasAsociadas;

    std::cout << "Total de arboles cargados: " << trees.numElementos() << std::endl;
    std::cout << "Total de cajas nido procesadas: " << nests.size() << std::endl;
    std::cout << "Cajas nido asociadas a un arbol: " << cajasAsociadas << std::endl;
    std::cout << "Cajas nido sin asociar: " << cajasSinAsociar << std::endl;

    // 5. Comparar el tiempo de enlazar las cajas con la malla y con el método de la P5
    compararTiemposEnlace();
}

/**
 * @brief Mide el tiempo de localizar el árbol más cercano (a menos de 10 m) de cada caja nido
 *        de dos formas: (1) con la malla regular y (2) como en la Práctica 5, recorriendo
 *        todos los árboles del multimap treeName. Muestra ambos tiempos y el % de mejora.
 */
void ControlParques::compararTiemposEnlace()
{
    const float DISTANCIA = 10.0f;
    const double DISTANCIA2 = DISTANCIA * DISTANCIA;

    // Extraemos las coordenadas de las cajas nido en un vector
    std::vector<UTM> coordsCajas;
    for (unsigned int i = 0; i < nests.size(); ++i)
        coordsCajas.push_back(nests[i].getCoord());

    // (1) Con la malla regular
    unsigned int encontradosMalla = 0;
    auto inicioMalla = std::chrono::steady_clock::now();
    for (unsigned int i = 0; i < coordsCajas.size(); ++i)
    {
        Arbol* arbol = grid.buscarMasCercana(coordsCajas[i].getX(), coordsCajas[i].getY(), DISTANCIA);
        if (arbol != nullptr)
            encontradosMalla++;
    }
    auto finMalla = std::chrono::steady_clock::now();

    // (2) Como en la Práctica 5: recorrer todos los árboles del multimap
    unsigned int encontradosP5 = 0;
    auto inicioP5 = std::chrono::steady_clock::now();
    for (unsigned int i = 0; i < coordsCajas.size(); ++i)
    {
        Arbol* masCercano = nullptr;
        double minDist2 = DISTANCIA2;
        std::multimap<std::string, Arbol*>::iterator it;
        for (it = treeName.begin(); it != treeName.end(); it++)
        {
            double d2 = it->second->getCoord().distancia2(coordsCajas[i]);
            if (d2 < minDist2)
            {
                minDist2 = d2;
                masCercano = it->second;
            }
        }
        if (masCercano != nullptr)
            encontradosP5++;
    }
    auto finP5 = std::chrono::steady_clock::now();

    double msMalla = std::chrono::duration<double, std::milli>(finMalla - inicioMalla).count();
    double msP5 = std::chrono::duration<double, std::milli>(finP5 - inicioP5).count();
    double mejora = (msP5 - msMalla) / msP5 * 100.0;

    std::cout << "TIEMPO DE ENLAZAR " << coordsCajas.size() << " CAJAS NIDO CON SU ÁRBOL MÁS CERCANO" << std::endl;
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "\t(1) Malla regular: " << msMalla << " ms (" << encontradosMalla << " cajas con árbol)" << std::endl;
    std::cout << "\t(2) Método de la P5 (multimap): " << msP5 << " ms (" << encontradosP5 << " cajas con árbol)" << std::endl;
    std::cout << std::setprecision(4);
    std::cout << "\tMejora en el tiempo: " << mejora << " %" << std::endl;
    std::cout << std::setprecision(0);
    std::cout << "\tLa malla es unas " << msP5 / msMalla << " veces más rápida" << std::endl;
    std::cout << std::defaultfloat << std::setprecision(6);
}

Parque* ControlParques::buscarParque(std::string nombre)
{
    std::map<int, Parque>::iterator it;
    for (it = parks.begin(); it != parks.end(); it++)
    {
        if (it->second.getNombre() == nombre)
            return &(it->second);
    }
    return nullptr;
}

std::vector<Arbol*> ControlParques::listaArbParque(const std::string &nombreParque)
{
    std::vector<Arbol*> resultado;
    Parque *parque = buscarParque(nombreParque);
    if (parque != nullptr)
        resultado = parque->get_contains();
    return resultado;
}

Arbol* ControlParques::arbolMasAlto()
{
    Arbol* masAlto = nullptr;
    float maxAltura = -1.0f;

    std::multimap<std::string, Arbol*>::iterator it;
    for (it = treeName.begin(); it != treeName.end(); it++)
    {
        if (it->second->getAltura() > maxAltura)
        {
            maxAltura = it->second->getAltura();
            masAlto = it->second;
        }
    }
    return masAlto;
}

unsigned int ControlParques::contarEspecies(const std::string &nombreParque)
{
    Parque *parque = buscarParque(nombreParque);
    if (parque == nullptr)
        return 0;
    return parque->contarEspecies();
}

unsigned int ControlParques::contarTipos()
{
    std::map<int, bool> tiposUnicos;
    std::map<std::string, Especie>::iterator it;
    for (it = varieties.begin(); it != varieties.end(); it++)
    {
        tiposUnicos[it->second.get_tipo_planta()] = true;
    }
    return tiposUnicos.size();
}

// Parques que tienen al menos un arbol con ese nombre comun (sin repetir)
std::vector<Parque*> ControlParques::listarParquesArbol(const std::string &nbreComun)
{
    std::vector<Parque*> resultado;
    std::pair<std::multimap<std::string, Arbol*>::iterator,
              std::multimap<std::string, Arbol*>::iterator> rango = treeName.equal_range(nbreComun);
    std::multimap<std::string, Arbol*>::iterator it;

    for (it = rango.first; it != rango.second; it++)
    {
        Parque *parque = it->second->getParque();
        if (parque != nullptr &&
            std::find(resultado.begin(), resultado.end(), parque) == resultado.end())
        {
            resultado.push_back(parque);
        }
    }
    return resultado;
}

// Todos los arboles con ese nombre comun exacto
std::vector<Arbol*> ControlParques::buscarArbolNcomun(const std::string &nbreComun)
{
    std::vector<Arbol*> resultado;
    std::pair<std::multimap<std::string, Arbol*>::iterator,
              std::multimap<std::string, Arbol*>::iterator> rango = treeName.equal_range(nbreComun);
    std::multimap<std::string, Arbol*>::iterator it;

    for (it = rango.first; it != rango.second; it++)
    {
        resultado.push_back(it->second);
    }
    return resultado;
}

// Todos los arboles cuyo nombre comun empieza por "comienzo"
std::vector<Arbol*> ControlParques::buscarArbolNcomunComienzo(const std::string &comienzo)
{
    std::vector<Arbol*> resultado;
    std::multimap<std::string, Arbol*>::iterator it = treeName.lower_bound(comienzo);

    // Como el multimap esta ordenado, los que empiezan igual van todos seguidos
    while (it != treeName.end() && it->first.compare(0, comienzo.size(), comienzo) == 0)
    {
        resultado.push_back(it->second);
        it++;
    }
    return resultado;
}

int ControlParques::contarArbolesBarrio(int numBarrio)
{
    int contador = 0;
    std::multimap<std::string, Arbol*>::iterator it;
    for (it = treeName.begin(); it != treeName.end(); it++)
    {
        if (it->second->getNumBarrio() == numBarrio)
        {
            contador++;
        }
    }
    return contador;
}

std::vector<Arbol*> ControlParques::buscarArbolesPorEspecieYDistrito(const std::string &nbreComun, int numDistrito)
{
    std::vector<Arbol*> resultado;
    std::pair<std::multimap<std::string, Arbol*>::iterator,
              std::multimap<std::string, Arbol*>::iterator> rango = treeName.equal_range(nbreComun);
    std::multimap<std::string, Arbol*>::iterator it;

    for (it = rango.first; it != rango.second; it++)
    {
        if (it->second->getNumDistrito() == numDistrito)
        {
            resultado.push_back(it->second);
        }
    }
    return resultado;
}

unsigned long ControlParques::djb2(const char* str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // Equivale a: hash * 33 + c
    }
    return hash;
}

Arbol* ControlParques::buscarArbol(const std::string& assetnum) {
    unsigned long clave = djb2(assetnum.c_str());
    return trees.buscar(clave);
}



std::vector<Arbol*> ControlParques::arbolesCajaDistrito(const std::string& ndistrito) {
    std::vector<Arbol*> resultado;
    for (std::vector<CajaNido>::iterator it = nests.begin(); it != nests.end(); ++it) {
        if (it->estaEnArbol() && it->get_distrito() == ndistrito) {
            Arbol* arb = it->getArbol();
            if (std::find(resultado.begin(), resultado.end(), arb) == resultado.end()) {
                resultado.push_back(arb);
            }
        }
    }
    return resultado;
}

unsigned int ControlParques::contarCajasEnArbol() {
    unsigned int contador = 0;
    for (std::vector<CajaNido>::iterator it = nests.begin(); it != nests.end(); ++it) {
        if (it->estaEnArbol()) {
            contador++;
        }
    }
    return contador;
}

std::vector<CajaNido*> ControlParques::cajasEnDistrito(const std::string& nbre_distrito) {
    std::vector<CajaNido*> resultado;
    for (std::vector<CajaNido>::iterator it = nests.begin(); it != nests.end(); ++it) {
        if (it->get_distrito() == nbre_distrito) {
            resultado.push_back(&(*it));
        }
    }
    return resultado;
}

std::vector<Parque*> ControlParques::parquesConCajaNido() {
    std::vector<Parque*> resultado;
    for (std::vector<CajaNido>::iterator it = nests.begin(); it != nests.end(); ++it) {
        if (it->estaEnArbol()) {
            Parque* p = it->getArbol()->getParque();
            if (p != nullptr && std::find(resultado.begin(), resultado.end(), p) == resultado.end()) {
                resultado.push_back(p);
            }
        }
    }
    return resultado;
}
void ControlParques::mostrarEstadoTabla() {
    trees.mostrarEstadoTabla();
}

// Redispersa la tabla de arboles a un nuevo tamaño (el siguiente primo a tam)
void ControlParques::redispersar(unsigned tam) {
    trees.redispersar(tam);
}


// Tamaño actual de la tabla hash de arboles
unsigned ControlParques::tamTabla() {
    return trees.tamTabla();
}

// Devuelve la linea del fichero cajas-nido.csv en la que esta la caja.
// La linea 1 es la cabecera, asi que la caja nests[0] esta en la linea 2.
unsigned int ControlParques::idCajaNido(CajaNido* caja) {
    return static_cast<unsigned int>(caja - &nests[0]) + 2;
}

// Devuelve la caja que ocupa esa linea del fichero (o nullptr si no existe)
CajaNido* ControlParques::buscarCajaNido(unsigned int linea) {
    if (linea < 2 || linea - 2 >= nests.size())
        return nullptr;
    return &nests[linea - 2];
}

Arbol* ControlParques::buscarArbolCercano(CajaNido& cn, float dist) {
    return grid.buscarMasCercana(cn.getX(), cn.getY(), dist);
}


std::vector<Arbol*> ControlParques::buscarArbolesRadio(Arbol* ab, float r) {
    if (ab == nullptr) {
        return {};
    }
    return grid.buscarRadio(ab->getX(), ab->getY(), r);
}

/**
 * @brief Elimina un árbol del sistema: de la malla, del multimap treeName, de su parque,
 *        de las cajas nido que lo tuvieran asociado y, por último, de la tabla hash.
 * @return true si el árbol existía y se ha borrado
 */
bool ControlParques::borrarArbol(const std::string &assetnum) {
    unsigned long clave = djb2(assetnum.c_str());
    Arbol* arbol = trees.buscar(clave);
    if (arbol == nullptr) {
        return false;
    }

    // 1. Quitarlo de la malla regular (está en la casilla de sus coordenadas)
    grid.borrar(arbol->getX(), arbol->getY(), arbol);

    // 2. Quitarlo del multimap treeName (solo la entrada que apunta a este árbol)
    std::pair<std::multimap<std::string, Arbol*>::iterator,
              std::multimap<std::string, Arbol*>::iterator> rango = treeName.equal_range(arbol->getNbreComun());
    for (std::multimap<std::string, Arbol*>::iterator it = rango.first; it != rango.second; ++it) {
        if (it->second == arbol) {
            treeName.erase(it);
            break;
        }
    }

    // 3. Quitarlo del vector de árboles de su parque
    Parque* parque = arbol->getParque();
    if (parque != nullptr) {
        std::vector<Arbol*> &contiene = parque->get_contains();
        std::vector<Arbol*>::iterator itPq = std::find(contiene.begin(), contiene.end(), arbol);
        if (itPq != contiene.end()) {
            contiene.erase(itPq);
        }
    }

    // 4. Por seguridad, desenlazar las cajas nido que apunten a él (no debería haber ninguna)
    for (unsigned int i = 0; i < nests.size(); ++i) {
        if (nests[i].getArbol() == arbol) {
            nests[i].setArbol(nullptr);
        }
    }

    // 5. Quitar su id de idsArboles
    std::vector<std::string>::iterator itId = std::find(idsArboles.begin(), idsArboles.end(), assetnum);
    if (itId != idsArboles.end()) {
        idsArboles.erase(itId);
    }

    // 6. Por último, borrarlo de la tabla hash (hasta aquí el puntero sigue siendo válido)
    return trees.borrar(clave);
}

/**
 * @brief Inserta un árbol nuevo en el sistema con todos sus enlaces: tabla hash, especie,
 *        parque, multimap treeName y malla regular.
 * @return true si se ha insertado; false si ya había un árbol con ese assetnum
 */
bool ControlParques::insertarArbol(const Arbol &arbol) {
    Arbol nuevo = arbol;

    // Enlace con su parque (buscado por código en parks)
    std::map<int, Parque>::iterator itParque = parks.find(nuevo.getNumParque());
    nuevo.setParque(itParque != parks.end() ? &(itParque->second) : nullptr);

    unsigned long clave = djb2(nuevo.getAssetnum().c_str());
    if (!trees.insertar(clave, nuevo)) {
        return false; // ya existe un árbol con esa id
    }

    // A partir de aquí trabajamos con el puntero al árbol guardado en la tabla hash
    Arbol* arbolHash = trees.buscar(clave);

    if (itParque != parks.end()) {
        itParque->second.insertarArbol(arbolHash);
    }
    treeName.insert(std::make_pair(arbolHash->getNbreComun(), arbolHash));
    grid.insertar(arbolHash->getX(), arbolHash->getY(), arbolHash);
    idsArboles.push_back(arbolHash->getAssetnum());
    return true;
}

// ======================== PARTE DE PAREJAS ========================

/**
 * @brief Aumenta la altura y el perímetro de los árboles de una especie dentro de un parque.
 *        Los árboles se obtienen como intersección entre los árboles del parque y los árboles
 *        con ese nombre común (treeName).
 * @param porcAltura porcentaje de aumento de la altura (ej: 3 para un 3%)
 * @param porcPerimetro porcentaje de aumento del perímetro
 * @return copia de los árboles modificados con sus datos de ANTES del cambio
 */
std::vector<Arbol> ControlParques::crecimientoEspecie(const std::string &nombreParque, const std::string &nbreComun,
                                                      float porcAltura, float porcPerimetro) {
    std::vector<Arbol> antes;
    Parque* parque = buscarParque(nombreParque);
    if (parque == nullptr) {
        return antes;
    }

    // Conjunto A: árboles del parque
    std::vector<Arbol*> delParque = parque->get_contains();

    // Conjunto B: árboles con ese nombre común
    std::vector<Arbol*> conNombre;
    std::pair<std::multimap<std::string, Arbol*>::iterator,
              std::multimap<std::string, Arbol*>::iterator> rango = treeName.equal_range(nbreComun);
    for (std::multimap<std::string, Arbol*>::iterator it = rango.first; it != rango.second; ++it) {
        conNombre.push_back(it->second);
    }

    // set_intersection necesita los dos conjuntos ordenados con el mismo criterio (por assetnum)
    auto porAssetnum = [](Arbol* a, Arbol* b) { return a->getAssetnum() < b->getAssetnum(); };
    std::sort(delParque.begin(), delParque.end(), porAssetnum);
    std::sort(conNombre.begin(), conNombre.end(), porAssetnum);

    std::vector<Arbol*> interseccion;
    std::set_intersection(delParque.begin(), delParque.end(),
                          conNombre.begin(), conNombre.end(),
                          std::back_inserter(interseccion), porAssetnum);

    // Guardamos una copia de cómo estaban y actualizamos los datos
    for (unsigned int i = 0; i < interseccion.size(); ++i) {
        Arbol* arbol = interseccion[i];
        antes.push_back(*arbol);
        if (arbol->getAltura() > 0)
            arbol->setAltura(arbol->getAltura() * (1 + porcAltura / 100.0f));
        if (arbol->getPerimetro() > 0)
            arbol->setPerimetro(arbol->getPerimetro() * (1 + porcPerimetro / 100.0f));
    }
    return antes;
}

/**
 * @brief Árbol más alto del parque con ese nombre (nullptr si no existe el parque o está vacío)
 */
Arbol* ControlParques::arbolMasAltoParque(const std::string &nombreParque) {
    Parque* parque = buscarParque(nombreParque);
    if (parque == nullptr) {
        return nullptr;
    }
    return parque->arbolMasAlto();
}

/**
 * @brief Árboles que hay a menos de radio metros de ab, sin contar al propio ab
 */
std::vector<Arbol*> ControlParques::arbolesAlrededor(Arbol* ab, float radio) {
    std::vector<Arbol*> alrededor = buscarArbolesRadio(ab, radio);
    std::vector<Arbol*>::iterator it = std::find(alrededor.begin(), alrededor.end(), ab);
    if (it != alrededor.end()) {
        alrededor.erase(it);
    }
    return alrededor;
}

/**
 * @brief Número de especies distintas (por nombre común) entre los árboles dados
 */
unsigned int ControlParques::contarEspeciesArboles(const std::vector<Arbol*> &arboles) {
    std::set<std::string> especies;
    for (unsigned int i = 0; i < arboles.size(); ++i) {
        especies.insert(arboles[i]->getNbreComun());
    }
    return especies.size();
}
