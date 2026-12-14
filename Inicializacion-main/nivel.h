#pragma once
#include <raylib.h>
#include <string>
#include <vector>
#include <map>
#include <utility>

// Tamano de cada casilla del mapa en pixeles (los tiles miden 64x64)
const int TAM_CASILLA = 64;

// Nivel del juego. Se dibuja a partir de un dibujo hecho con texto:
//   #  pared        .  piso
//   P  jugador      E  enemigo zombie (persigue)
//   O  objeto (espada en el piso)   S  salida (meta)
//   C  cofre        M  monticulo
//   R  robot (patrulla)   p  punto de patrulla del robot (en orden de lectura)

class Nivel {
    private:
        std::map<std::string, Texture2D> texturas;
        std::vector<std::vector<std::string>> dibujo;
        std::map<std::pair<int, int>, std::string> entidades;

        // Esquina superior izquierda de una casilla, util para colocar personajes y objetos
        Vector2 EsquinaDe(int fila, int col) const {
            return { (float)(col * TAM_CASILLA),
                     (float)(fila * TAM_CASILLA) };
        }

        // Busca en 'entidades' y, si no encuentra, revisa casillas directas en 'dibujo'
        std::vector<Vector2> Buscar(const std::string& caracter) const {
            std::vector<Vector2> encontrados;
            for (const auto& [pos, tipo] : entidades) {
                if (tipo == caracter) {
                    encontrados.push_back(EsquinaDe(pos.first, pos.second));
                }
            }
            if (!encontrados.empty()) {
                return encontrados;
            }
            for (int f = 0; f < (int)dibujo.size(); f++) {
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    if (dibujo[f][c] == caracter) {
                        encontrados.push_back(EsquinaDe(f, c));
                    }
                }
            }
            return encontrados;
        }

    public:
        // Nivel 1. Llamar despues de InitWindow, porque carga imagenes.
        void CargarNivel1();

        bool ColocarEntidad(int fila, int col, const std::string& entidad) {
            if (fila < 0 || fila >= (int)dibujo.size())
                return false;
            if (col < 0 || col >= (int)dibujo[fila].size())
                return false;
            if (dibujo[fila][col].rfind("PI", 0) != 0)
                return false;
            if (entidades.count({fila, col}) > 0)
                return false;
            entidades[{fila, col}] = entidad;
            return true;
        }

        // Tamano total del nivel en pixeles
        int Ancho() const { return dibujo.empty() ? 0 : (int)dibujo[0].size() * TAM_CASILLA; }
        int Alto()  const { return (int)dibujo.size() * TAM_CASILLA; }

        // Posiciones iniciales (esquina superior izquierda de la casilla, en pixeles)
        Vector2 InicioJugador() const {
            std::vector<Vector2> p = Buscar("P");
            return p.empty() ? Vector2{TAM_CASILLA, TAM_CASILLA} : p[0];
        }
        Vector2 Salida() const {
            std::vector<Vector2> s = Buscar("S");
            return s.empty() ? Vector2{0, 0} : s[0];
        }

        std::vector<Vector2> Enemigos() const { return Buscar("E"); }
        std::vector<Vector2> Robots() const { return Buscar("R"); }
        std::vector<Vector2> PuntosPatrulla() const { return Buscar("p"); }
        std::vector<Vector2> Objetos() const { return Buscar("O"); }
        std::vector<Vector2> Cofres() const { return Buscar("C"); }
        std::vector<Vector2> Llaves() const { return Buscar("K"); }
        std::vector<Vector2> Pociones() const { return Buscar("V"); }
        std::vector<Vector2> PuntosMonticulo() const { return Buscar("M"); }
        std::vector<Vector2> BuscarPuerta(const std::string& token) const { return Buscar(token); }

        // true si la casilla es una pared (fuera del mapa tambien cuenta como pared)
        bool EsPared(int fila, int col) const {
            if (fila < 0 || fila >= (int)dibujo.size()) return true;
            if (col < 0 || col >= (int)dibujo[fila].size()) return true;
            return dibujo[fila][col] == "PA1"  || dibujo[fila][col] == "PA2"  || dibujo[fila][col] == "PA3"  ||
                   dibujo[fila][col] == "PA4"  || dibujo[fila][col] == "PA5"  || dibujo[fila][col] == "PA6"  ||
                   dibujo[fila][col] == "PA7"  || dibujo[fila][col] == "PA8"  || dibujo[fila][col] == "PA9"  ||
                   dibujo[fila][col] == "PA10" || dibujo[fila][col] == "PA11" || dibujo[fila][col] == "PA12" ||
                   dibujo[fila][col] == "PA13" || dibujo[fila][col] == "PA14" || dibujo[fila][col] == "PA15" ||
                   dibujo[fila][col] == "PA16" || dibujo[fila][col] == "PA17" || dibujo[fila][col] == "PA18" ||
                   dibujo[fila][col] == "PA19";
        }

        // El nivel como matriz de enteros (0 = piso, 1 = pared): es el formato que usa
        // BuscarRutaBFS (el tipo Mapa de bfs.h).
        std::vector<std::vector<int>> ComoMatriz() const {
            std::vector<std::vector<int>> matriz;
            for (int f = 0; f < (int)dibujo.size(); f++) {
                std::vector<int> fila;
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    if (dibujo[f][c] == "PA1"  || dibujo[f][c] == "PA2"  || dibujo[f][c] == "PA3"  ||
                        dibujo[f][c] == "PA4"  || dibujo[f][c] == "PA5"  || dibujo[f][c] == "PA6"  ||
                        dibujo[f][c] == "PA7"  || dibujo[f][c] == "PA8"  || dibujo[f][c] == "PA9"  ||
                        dibujo[f][c] == "PA10" || dibujo[f][c] == "PA11" || dibujo[f][c] == "PA12" ||
                        dibujo[f][c] == "PA13" || dibujo[f][c] == "PA14" || dibujo[f][c] == "PA15" ||
                        dibujo[f][c] == "PA16" || dibujo[f][c] == "PA17" || dibujo[f][c] == "PA18" ||
                        dibujo[f][c] == "PA19") {
                        fila.push_back(1);
                    } else {
                        fila.push_back(0);
                    }
                }
                matriz.push_back(fila);
            }
            return matriz;
        }

        // true si un rectangulo (por ejemplo el del jugador) toca alguna pared.
        // Sirve para las colisiones.
        bool ChocaConPared(Rectangle r) const {
            for (int f = 0; f < (int)dibujo.size(); f++) {
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    if (!EsPared(f, c)) continue;
                    Rectangle casilla = { (float)(c * TAM_CASILLA), (float)(f * TAM_CASILLA),
                                          (float)TAM_CASILLA, (float)TAM_CASILLA };
                    if (CheckCollisionRecs(r, casilla)) return true;
                }
            }
            return false;
        }

        // Dibuja el nivel completo
        void Dibujar() const {
            for (int f = 0; f < (int)dibujo.size(); f++) {
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    Rectangle destino = { (float)(c * TAM_CASILLA), (float)(f * TAM_CASILLA),
                                          (float)TAM_CASILLA, (float)TAM_CASILLA };
                    std::string ch = dibujo[f][c];

                    // La pared mide 64x128: usamos solo la mitad de arriba
                    if (ch == "PA1"  || ch == "PA2"  || ch == "PA3"  || ch == "PA4"  || ch == "PA5"  || ch == "PA6"  ||
                        ch == "PA7"  || ch == "PA8"  || ch == "PA9"  || ch == "PA10" || ch == "PA11" || ch == "PA12" ||
                        ch == "PA13" || ch == "PA14" || ch == "PA15" || ch == "PA16" || ch == "PA17" || ch == "PA18" ||
                        ch == "PA19") {
                        Rectangle origen = { 0, 0, 64, 64 };
                        auto pared = texturas.find(ch);
                        if (pared != texturas.end()) {
                            Texture2D textura = pared->second;
                            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
                        }
                    } else {
                        auto piso = texturas.find(ch);
                        if (piso != texturas.end()) {
                            Texture2D textura = piso->second;
                            Rectangle origen = { 0, 0, (float)textura.width, (float)textura.height };
                            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
                        }
                        if (ch == "PU1" || ch == "PU2" || ch == "PU3" || ch == "PU4" || (ch.size() >= 2 && ch.substr(0, 2) == "PB")) {
                            auto puerta = texturas.find((ch.size() >= 2 && ch.substr(0, 2) == "PB") ? "PU1" : ch);
                            if (puerta != texturas.end()) {
                                Texture2D textura = puerta->second;
                                Rectangle o = { 0, 0, (float)textura.width, (float)textura.height };
                                DrawTexturePro(textura, o, destino, {0, 0}, 0.0f, WHITE);
                            }
                        }
                    }
                }
            }
        }

        void LiberarRecursos() {
            for (const auto& [id, textura] : texturas) {
                UnloadTexture(textura);
            }
            texturas.clear();
        }
};