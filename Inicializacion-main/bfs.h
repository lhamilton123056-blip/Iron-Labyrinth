#pragma once
#include <vector>

// Una casilla del mapa: fila y columna dentro de la matriz
struct Casilla {
    int fila;
    int col;
};

// El mapa es una matriz de enteros: 0 = piso (se puede caminar), 1 = pared (bloqueado)
using Mapa = std::vector<std::vector<int>>;

// Busca el camino mas corto de inicio a destino usando BFS.
// Regresa la lista de casillas del camino (incluye inicio y destino).
// Si no existe camino, regresa una lista vacia.
std::vector<Casilla> BuscarRutaBFS(const Mapa& mapa, Casilla inicio, Casilla destino);