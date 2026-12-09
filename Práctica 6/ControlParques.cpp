//
// Created by Oier Universidad on 13/10/2026.
//

#include "ControlParques.h"
#include "MallaRegular.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <algorithm>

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
    grid = MallaRegular<Arbol*>(xMin, yMin, xMax, yMax, 170);
    for (unsigned int i = 0; i < idsArboles.size(); ++i)
    {
        Arbol* arbolHash = trees.buscar(djb2(idsArboles[i].c_str()));
        if (arbolHash != nullptr)
        {
            grid.insertar(arbolHash->getX(), arbolHash->getY(), arbolHash);
        }
    }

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

        CajaNido caja(distrito, campos[1], campos[2], posCaja);

        Arbol* masCercano = nullptr;
        double minDist2 = 100.0;

        std::multimap<std::string, Arbol*>::iterator it;
        for (it = treeName.begin(); it != treeName.end(); it++)
        {
            double d2 = it->second->getCoord().distancia2(posCaja);
            if (d2 < minDist2)
            {
                minDist2 = d2;
                masCercano = it->second;
            }
        }
        caja.setArbol(masCercano);
        nests.push_back(caja);
    }
    fCajas.close();
    unsigned int cajasAsociadas = contarCajasEnArbol();
    unsigned int cajasSinAsociar = nests.size() - cajasAsociadas;

    std::cout << "Total de arboles cargados: " << trees.numElementos() << std::endl;
    std::cout << "Total de cajas nido procesadas: " << nests.size() << std::endl;
    std::cout << "Cajas nido asociadas a un arbol: " << cajasAsociadas << std::endl;
    std::cout << "Cajas nido sin asociar: " << cajasSinAsociar << std::endl;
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
