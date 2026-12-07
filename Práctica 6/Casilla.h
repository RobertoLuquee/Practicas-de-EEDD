//
// Created by Roberto Luque Peña on 07/12/2026.
//

#ifndef PRACTICA6_CASILLA_H
#define PRACTICA6_CASILLA_H

#include <list>

template<typename T>
class MallaRegular;

template<typename T>
class Casilla{
    std::list<T> puntos;
public:
    friend class MallaRegular<T>;
    Casilla(): puntos() {}
    void insertar(const T &dato) { puntos.push_back(dato); }
    T *buscar(const T &dato);
    bool borrar(const T &dato);

    };

#endif //PRACTICA6_CASILLA_H