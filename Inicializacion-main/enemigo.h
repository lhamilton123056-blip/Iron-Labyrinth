#pragma once
#include <raylib.h>
#include <vector>
#include "bfs.h"

// Tamano con el que se dibuja el enemigo (cabe en un pasillo de 64 px)
const float TAM_ENEMIGO = 56.0f;

// Enemigo zombie. Camina siguiendo la ruta (lista de casillas) que le da el BFS.
class Enemigo{
    private:
        Vector2 posicion;            // esquina superior izquierda del sprite, en pixeles
        float velocidad;
        std::vector<Casilla> ruta;   // camino calculado por el BFS
        size_t indiceRuta;           // a cual casilla de la ruta va caminando

        Texture2D caminar[8];
        Texture2D reposo;
        Rectangle source;
        Rectangle dest;
        int frameActual;
        float tiempoAnimacion;
        float duracionFrame;
        bool mirandoIzquierda;
        bool moviendose;
    public:
        Enemigo(float x, float y, float velocidad);
        void CargarTexturas();
        void AsignarRuta(const std::vector<Casilla>& nuevaRuta);
        bool TieneRuta() const;
        Vector2 GetPosicion() const;
        Casilla GetCasilla() const;   // casilla del mapa donde esta (segun el centro del sprite)
        void Mover(float dt);         // avanza hacia la siguiente casilla de la ruta
        void ActualizarAnimacion(float dt);
        void Dibujar();
        void LiberarRecursos();
};