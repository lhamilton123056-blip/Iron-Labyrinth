#pragma once
#include <raylib.h>
#include <string>
#include <vector>
#include <map>

// Tamano de cada casilla del mapa en pixeles (los tiles miden 64x64)
const int TAM_CASILLA = 64;

// Nivel del juego. Se dibuja a partir de un dibujo hecho con texto:
//   #  pared        .  piso
//   P  jugador      E  enemigo zombie (persigue)
//   O  objeto (espada en el piso)   S  salida (meta)
//   C  cofre
//   R  robot (patrulla)   p  punto de patrulla del robot (en orden de lectura)
std::map<std::string, Texture2D> texturas;

class Nivel {
    private:




        std::vector<std::string> dibujo;
        Texture2D piso;
        Texture2D pared;
        Texture2D puerta;

        // Centro de una casilla, util para colocar personajes y objetos
        Vector2 EsquinaDe(int fila, int col) const {
            return { (float)(col * TAM_CASILLA), 
                     (float)(fila * TAM_CASILLA) };
        }

        // Busca todas las casillas que tengan cierto caracter del dibujo
        std::vector<Vector2> Buscar(char caracter) const {
            std::vector<Vector2> encontrados;
            for (int f = 0; f < (int)dibujo.size(); f++) {
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    if (dibujo[f][c] == caracter) encontrados.push_back(EsquinaDe(f, c));
                }
            }
            return encontrados;
        }

    public:
        // Nivel 1. Llamar despues de InitWindow, porque carga imagenes.
        void CargarNivel1() {
            dibujo = {
                "###################################################",
                "###################################################",
                "###################################################",
                "###################################################",
                "###################################################",
                "###################################################",
                "####################C.....E.#######################",
                "###########################.....R......############",
                "######################################.############",
                "################.C..E...O...........##.############",     // sala de objetos: C = cofre, O = espadas en el piso
                "###################################.##.############",     // la entrada a la sala esta en la columna 7
                "############C###P....#.....O...........############",
                "############.###.##.##.##.##..####..###############",
                "############.###.....#.#.......##...###############",
                "############.#####.....#####......#################",
                "############.###....p.....E...###...###############",
                "############.###..##.##.##......O##.################",
                "############....R...p#.#....######........#########",
                "#########################################.#########", 
                "#########################################.#########",
                "#########################################S#########",
                "###################################################", 
                "###################################################",
                "###################################################"
            };
            piso   = LoadTexture("assets/Mapa/floor_wood_planks.png");
            pared  = LoadTexture("assets/Mapa/wall_brick_stone_both.png");
            puerta = LoadTexture("assets/Mapa/door_wood_window_lit.png");
        }

        // Tamano total del nivel en pixeles
        int Ancho() const { return dibujo.empty() ? 0 : (int)dibujo[0].size() * TAM_CASILLA; }
        int Alto()  const { return (int)dibujo.size() * TAM_CASILLA; }

        // Posiciones iniciales (esquina superior izquierda de la casilla, en pixeles)
        Vector2 InicioJugador() const {
            std::vector<Vector2> p = Buscar('P');
            return p.empty() ? Vector2{TAM_CASILLA, TAM_CASILLA} : p[0];
        }
        Vector2 Salida() const {
            std::vector<Vector2> s = Buscar('S');
            return s.empty() ? Vector2{0, 0} : s[0];
        }
        std::vector<Vector2> Enemigos() const { return Buscar('E'); }
        std::vector<Vector2> Robots() const { return Buscar('R'); }
        std::vector<Vector2> PuntosPatrulla() const { return Buscar('p'); }
        std::vector<Vector2> Objetos() const { return Buscar('O'); }
        std::vector<Vector2> Cofres() const { return Buscar('C'); }

        // true si la casilla es una pared (fuera del mapa tambien cuenta como pared)
        bool EsPared(int fila, int col) const {
            if (fila < 0 || fila >= (int)dibujo.size()) return true;
            if (col < 0 || col >= (int)dibujo[fila].size()) return true;
            return dibujo[fila][col] == '#';
        }

        // El nivel como matriz de enteros (0 = piso, 1 = pared): es el formato que usa
        // BuscarRutaBFS (el tipo Mapa de bfs.h).
        std::vector<std::vector<int>> ComoMatriz() const { // GRAFOOO 
            std::vector<std::vector<int>> matriz;
            for (int f = 0; f < (int)dibujo.size(); f++) {
                std::vector<int> fila;
                for (int c = 0; c < (int)dibujo[f].size(); c++) {
                    fila.push_back(dibujo[f][c] == '#' ? 1 : 0);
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
                    if (dibujo[f][c] != '#') continue;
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
                    char ch = dibujo[f][c];

                    if (ch == '#') {
                        // La pared mide 64x128: usamos solo la mitad de arriba
                        Rectangle origen = { 0, 0, 64, 64 };
                        DrawTexturePro(pared, origen, destino, {0, 0}, 0.0f, WHITE);
                    } else {
                        Rectangle origen = { 0, 0, (float)piso.width, (float)piso.height };
                        DrawTexturePro(piso, origen, destino, {0, 0}, 0.0f, WHITE);

                        if (ch == 'S') {
                            Rectangle o = { 0, 0, (float)puerta.width, (float)puerta.height };
                            DrawTexturePro(puerta, o, destino, {0, 0}, 0.0f, WHITE);
                        }
                    }
                }
            }
        }

        void LiberarRecursos() {
            UnloadTexture(piso);
            UnloadTexture(pared);
            UnloadTexture(puerta); 

            for(const auto& [id, textura] : texturas){
                UnloadTexture(textura);
            }
        }
};