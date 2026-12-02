// Prueba del BFS en consola (no usa Raylib)
#include "bfs.h"
#include <iostream>

void ImprimirRuta(const std::vector<Casilla>& ruta) {
    if (ruta.empty()) {
        std::cout << "No hay camino\n";
        return;
    }
    for (size_t i = 0; i < ruta.size(); i++) {
        std::cout << "(" << ruta[i].fila << "," << ruta[i].col << ")";
        if (i + 1 < ruta.size()) std::cout << " -> ";
    }
    std::cout << "\nPasos: " << ruta.size() - 1 << "\n";
}

int main() {
    // 0 = piso, 1 = pared
    Mapa mapa = {
        {0, 0, 0, 1},
        {1, 1, 0, 1},
        {0, 0, 0, 0}
    };

    std::cout << "--- Prueba 1: (0,0) a (2,3) ---\n";
    ImprimirRuta(BuscarRutaBFS(mapa, {0, 0}, {2, 3}));

    std::cout << "\n--- Prueba 2: destino encerrado por paredes ---\n";
    Mapa cerrado = {
        {0, 1, 0},
        {1, 1, 1},
        {0, 1, 0}
    };
    ImprimirRuta(BuscarRutaBFS(cerrado, {0, 0}, {2, 2}));

    std::cout << "\n--- Prueba 3: inicio igual al destino ---\n";
    ImprimirRuta(BuscarRutaBFS(mapa, {0, 0}, {0, 0}));

    return 0;
}