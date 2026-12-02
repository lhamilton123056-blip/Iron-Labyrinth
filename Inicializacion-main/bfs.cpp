#include "bfs.h"
#include <queue>
#include <algorithm>

std::vector<Casilla> BuscarRutaBFS(const Mapa& mapa, Casilla inicio, Casilla destino) {
    std::vector<Casilla> ruta;
    int filas = mapa.size();
    if (filas == 0) return ruta;
    int cols = mapa[0].size();

    // Una casilla es valida si esta dentro del mapa y es piso (0)
    auto valida = [&](int f, int c) {
        return f >= 0 && f < filas && c >= 0 && c < cols && mapa[f][c] == 0;
    };
    if (!valida(inicio.fila, inicio.col) || !valida(destino.fila, destino.col)) {
        return ruta;
    }

    // Que casillas ya visitamos y desde cual llegamos a cada una
    std::vector<std::vector<bool>> visitada(filas, std::vector<bool>(cols, false));
    std::vector<std::vector<Casilla>> padre(filas, std::vector<Casilla>(cols, Casilla{-1, -1}));

    std::queue<Casilla> cola;
    cola.push(inicio);
    visitada[inicio.fila][inicio.col] = true;

    // Vecinos: arriba, abajo, izquierda, derecha
    const int df[4] = {-1, 1, 0, 0};
    const int dc[4] = {0, 0, -1, 1};

    bool encontrado = false;
    while (!cola.empty()) {
        Casilla actual = cola.front();
        cola.pop();

        if (actual.fila == destino.fila && actual.col == destino.col) {
            encontrado = true;
            break;
        }
        for (int i = 0; i < 4; i++) {
            int nf = actual.fila + df[i];
            int nc = actual.col + dc[i];
            if (valida(nf, nc) && !visitada[nf][nc]) {
                visitada[nf][nc] = true;
                padre[nf][nc] = actual;
                cola.push(Casilla{nf, nc});
            }
        }
    }
    if (!encontrado) return ruta;  // no hay camino

    // Reconstruimos el camino de atras hacia adelante y lo volteamos
    Casilla c = destino;
    while (!(c.fila == inicio.fila && c.col == inicio.col)) {
        ruta.push_back(c);
        c = padre[c.fila][c.col];
    }
    ruta.push_back(inicio);
    std::reverse(ruta.begin(), ruta.end());
    return ruta;
}