cmake_minimum_required(VERSION 3.10)
project(Practica6)

set(CMAKE_CXX_STANDARD 14)


add_executable(Practica6 main.cpp Especie.cpp
        Parque.cpp
        Parque.h
        ControlParques.cpp
        ControlParques.h
        Arbol.cpp
        Arbol.h
        ThashArbol.cpp
        ThashArbol.h
        CajaNido.cpp
        CajaNido.h
        UTM.cpp
        UTM.h
        MallaRegular.h
        Casilla.h)
