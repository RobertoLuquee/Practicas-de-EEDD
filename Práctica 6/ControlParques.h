    #ifndef CONTROLPARQUES_H
#define CONTROLPARQUES_H

#include <string>
#include <vector>
#include <list>
#include <map>

#include "Arbol.h"
#include "Parque.h"
#include "Especie.h"
#include "CajaNido.h"
#include "MallaRegular.h"
#include "ThashArbol.h"

class ControlParques {
private:
    std::map <int,Parque> parks;
    ThashArbol trees;
    std::map<std::string,Especie> varieties;
    std::multimap<std::string, Arbol*> treeName;
    std::vector <CajaNido> nests;
    MallaRegular<Arbol*> grid;

    unsigned long djb2(const char* str);
    std::vector<std::string> idsArboles;
    void compararTiemposEnlace(); //tiempo de enlazar cajas con malla vs metodo de la p5

public:
    ControlParques(const std::string &fichEspecies,
                   const std::string &fichParques,
                   const std::string &fichArboles,
                   const std::string &fichCajas);


    // Métodos de las prácticas anteriores
    Parque* buscarParque(std::string nombre);
    Arbol* buscarArbol(const std::string &assetnum);
    std::vector<Arbol*> listaArbParque(const std::string &nombreParque);
    Arbol* arbolMasAlto();
    std::vector<Arbol*> buscarArbolesRango(const std::string &asNumMin, const std::string &asNumMax);
    unsigned int contarEspecies(const std::string &nombreParque);
    unsigned int contarTipos();

    // Métodos nuevos de la práctica 4
    std::vector<Parque*> listarParquesArbol(const std::string &nbreComun);
    std::vector<Arbol*> buscarArbolNcomun(const std::string &nbreComun);
    std::vector<Arbol*> buscarArbolNcomunComienzo(const std::string &comienzo);
    int contarArbolesBarrio(int numBarrio);
    std::vector<Arbol*> buscarArbolesPorEspecieYDistrito(const std::string &nbreComun, int numDistrito);
    const std::vector<std::string>& getIdsArboles() const { return idsArboles; }
    std::vector<Arbol*> arbolesCajaDistrito(const std::string& ndistrito);
    unsigned int contarCajasEnArbol();
    std::vector<CajaNido*> cajasEnDistrito(const std::string& nbre_distrito);
    unsigned int getTotalCajas() const { return nests.size(); }
    const std::vector<CajaNido>& getNests() const { return nests; }
    const std::vector<CajaNido>& get_nests() const { return nests; } // nombre que usa el main de la profesora
    unsigned int idCajaNido(CajaNido* caja);      // linea del fichero en la que esta la caja
    CajaNido* buscarCajaNido(unsigned int linea); // caja que esta en esa linea del fichero
    unsigned tamTabla();
    std::vector<Parque*> parquesConCajaNido();
    void mostrarEstadoTabla();
    // Parte de parejas
    void redispersar(unsigned tam);
    Arbol* buscarArbolCercano(CajaNido& cn, float dist = 10.0f);
    std::vector<Arbol*> buscarArbolesRadio(Arbol* ab, float r);

    // Nuevas funciones de la práctica 6
    bool borrarArbol(const std::string &assetnum);
    bool insertarArbol(const Arbol &arbol);
    const std::multimap<std::string, Arbol*>& gettreename() const { return treeName; }

    // Parte de parejas de la práctica 6
    std::vector<Arbol> crecimientoEspecie(const std::string &nombreParque, const std::string &nbreComun,
                                          float porcAltura, float porcPerimetro);
    Arbol* arbolMasAltoParque(const std::string &nombreParque);
    std::vector<Arbol*> arbolesAlrededor(Arbol* ab, float radio);
    unsigned int contarEspeciesArboles(const std::vector<Arbol*> &arboles);
};

#endif
