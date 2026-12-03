#pragma once
#include <cmath>
#include "bfs.h"
#include "nivel.h"   // aqui esta TAM_CASILLA (64), no la repetimos

// De pixeles a casilla del mapa (fila y columna)
inline Casilla PixelACasilla(float x, float y) {
    return Casilla{ (int)std::floor(y / TAM_CASILLA),
                    (int)std::floor(x / TAM_CASILLA) };
}

// De casilla a pixeles: regresa la esquina superior izquierda de la casilla
inline void CasillaAPixel(Casilla c, float &x, float &y) {
    x = c.col * TAM_CASILLA;
    y = c.fila * TAM_CASILLA;
}