//
// Created by Roberto Luque Peña on 07/12/2026.
//

#ifndef PRACTICA6_MALLAREGULAR_H
#define PRACTICA6_MALLAREGULAR_H
#include <vector>
#include "Casilla.h"


template<typename T>
class MallaRegular {

    float xMin, yMin, xMax, yMax; // Tamaño real global
    float tamaCasillaX, tamaCasillaY; // Tamaño real de cada casilla
    std::vector<std::vector<Casilla<T> > > mr; // Vector 2D de casillas
    Casilla<T> *obtenerCasilla(float x, float y);
    public:
        MallaRegular(float aXMin, float aYMin, float aXMax, float aYMax, int aNDiv);
        void insertar(float x, float y, const T &dato);
        T *buscar(float x, float y, const T &dato);
        bool borrar(float x, float y, const T &dato);
    };


#endif //PRACTICA6_MALLAREGULAR_H