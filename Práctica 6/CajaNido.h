//
// Created by Oier Universidad on 24/11/2026.
//
#include <string>
#include "UTM.h"
#ifndef PRACTICA3_CAJANIDO_H
#define PRACTICA3_CAJANIDO_H

class Arbol;
class ControlParques;
class CajaNido {

private:
    std::string distrito;
    std::string barrio;
    std::string ubicacion;
    UTM coord;
    Arbol* itsTree=nullptr;// del uml que va inicializado a nulo.
    ControlParques* control = nullptr; //nueva relacion con cntrol de parques

public:
    std::string get_barrio() const;
    void setControl(ControlParques* ctrl) { control = ctrl; }
    Arbol * get_its_tree() const;
    Arbol* buscarArbolCercano(float distancia = 10.0f);
    CajaNido()=default;
    CajaNido(std::string dist, std::string barr, std::string ubic, UTM c);
    void setArbol(Arbol* a);
    Arbol* getArbol() const;
    CajaNido(std::string dist, std::string barr, std::string ubic, UTM c, ControlParques* ctrl = nullptr);
    std::string get_distrito() const;
    std::string getUbicacion() const { return ubicacion; }

    UTM get_coord() const;
    UTM getCoord() const { return coord; } // nombre que usa el main de la profesora

    bool estaEnArbol() const;

    double getX() const { return coord.getX(); }
    double getY() const { return coord.getY(); }
};


#endif //PRACTICA3_CAJANIDO_H