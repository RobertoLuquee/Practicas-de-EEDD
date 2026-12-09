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
    int nDiv;
    std::vector<std::vector<Casilla<T> > > mr; // Vector 2D de casillas
    Casilla<T> *obtenerCasilla(float x, float y);
    int limitar(int indice); //añado esta funcion para que no se salga del vector
public:
    MallaRegular() : xMin(0), yMin(0), xMax(1), yMax(1), tamaCasillaX(1), tamaCasillaY(1), nDiv(1) {}
    MallaRegular(float aXMin, float aYMin, float aXMax, float aYMax, int aNDiv);
    void insertar(float x, float y, const T &dato);
    T *buscar(float x, float y, const T &dato);
    bool borrar(float x, float y, const T &dato);
    std::vector<T> buscarRadio(float xcentro, float ycentro, float radio=10);
    T buscarMasCercana (float x, float y, float radio=10);
    T buscar (float x, float y);
    unsigned maxElementosPorCelda();
    float promedioElementosPorCelda();
};

template<typename T>
MallaRegular<T>::MallaRegular(float aXMin, float aYMin, float aXMax, float aYMax, int aNDiv) :
xMin(aXMin), yMin(aYMin), xMax(aXMax), yMax(aYMax),nDiv(aNDiv){
    tamaCasillaX = (xMax - xMin)/aNDiv;
    tamaCasillaY = (yMax - yMin)/aNDiv;
    mr.insert(mr.begin(), aNDiv, std::vector<Casilla<T> >(aNDiv));
}
template<typename T>
Casilla<T> *MallaRegular<T>::obtenerCasilla (float x, float y){
    int i = limitar((x - xMin) / tamaCasillaX);
    int j = limitar((y - yMin) / tamaCasillaY);
    return &mr[i][j];
}
template<typename T>
void MallaRegular<T>::insertar(float x, float y, const T& dato){
    Casilla<T> *c = obtenerCasilla(x,y);
    c->insertar(dato);
}
template<typename T>
bool MallaRegular<T>::borrar(float x, float y, const T& dato) {
    Casilla<T> *c = obtenerCasilla(x,y);
    return c->borrar(dato);
}
template<typename T>
  std::vector<T> MallaRegular<T>::buscarRadio(float xcentro,
  float ycentro, float radio) {
    std::vector<T> resultado;

    // Las casillas que toca el cuadrado que rodea al círculo
    int iMin = limitar((xcentro - radio - xMin) / tamaCasillaX);
    int iMax = limitar((xcentro + radio - xMin) / tamaCasillaX);
    int jMin = limitar((ycentro - radio - yMin) / tamaCasillaY);
    int jMax = limitar((ycentro + radio - yMin) / tamaCasillaY);

    double radio2 = (double) radio * radio;
    // Recorro esas casillas y sus puntos
    for (int i = iMin; i <= iMax; i++) {
        for (int j = jMin; j <= jMax; j++) {
            typename std::list<T>::iterator it;
            for (it = mr[i][j].puntos.begin(); it !=mr[i][j].puntos.end(); ++it) {
                // Me quedo solo con los que están dentro del círculo
                double dx = (*it)->getX() - xcentro;
                double dy = (*it)->getY() - ycentro;
                if (dx * dx + dy * dy <= radio2)
                    resultado.push_back(*it);
            }
        }
    }
    return resultado;
}
template<typename T>
 int MallaRegular<T>::limitar(int indice) {
    if (indice < 0) return 0;
    if (indice >= nDiv) return nDiv - 1;
    return indice;
}
template<typename T>
T MallaRegular<T>::buscarMasCercana(float x, float y, float
radio) {
    // Uso la funcion para todos los elementos que esten en el radio
    std::vector<T> candidatos = buscarRadio(x, y, radio);

    // y de ellos me quedo con el más cercano
    T masCercano = nullptr;
    double minDist2 = (double) radio * radio;// nada puede estar más lejos que el radio
        for (unsigned i = 0; i < candidatos.size(); i++) {
            double dx = candidatos[i]->getX() - x;
            double dy = candidatos[i]->getY() - y;
            double d2 = dx * dx + dy * dy;
            if (d2 <= minDist2) {
                minDist2 = d2;
                masCercano = candidatos[i];
            }
        }
    return masCercano; //nullptr si no había ninguno en el radio
}
template<typename T>
T MallaRegular<T>::buscar(float x, float y) {
    return buscarMasCercana(x, y, 0.5);
}

template<typename T>
T *MallaRegular<T>::buscar(float x, float y, const T &dato) {
    Casilla<T> *c = obtenerCasilla(x, y);
    return c->buscar(dato);
}

template<typename T>
unsigned MallaRegular<T>::maxElementosPorCelda() {
    unsigned max = 0;
    for (int i = 0; i < nDiv; i++) {
        for (int j = 0; j < nDiv; j++) {
            if (mr[i][j].puntos.size() > max)
                max = mr[i][j].puntos.size();
        }
    }
    return max;
}
template<typename T>
float MallaRegular<T>::promedioElementosPorCelda() {
    unsigned total = 0;
    for (int i = 0; i < nDiv; i++) {
        for (int j = 0; j < nDiv; j++) {
            total += mr[i][j].puntos.size();
        }
    }
    return (float) total / (nDiv * nDiv);
}

#endif //PRACTICA6_MALLAREGULAR_H