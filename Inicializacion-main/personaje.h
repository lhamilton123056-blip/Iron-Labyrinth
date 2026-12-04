#pragma once
#include <raylib.h>

// Clase base de todo lo que se mueve y se anima en el juego (jugador, enemigos).
// Es abstracta: cada hijo decide COMO se mueve (Mover) y QUE imagenes usa (CargarTexturas).
class Personaje {
protected:
    Vector2 posicion;          // esquina superior izquierda del sprite, en pixeles
    Vector2 origin;
    float velocidad;
    float tamano;              // lado del sprite cuando se dibuja (cuadrado)

    Texture2D caminar[8];
    Texture2D reposo;
    Rectangle source;
    Rectangle dest;
    int frameActual;
    float tiempoAnimacion;
    float duracionFrame;
    bool mirandoIzquierda;     // true solo mientras camina hacia la izquierda
    bool moviendose;

    // Carga la imagen de reposo y las 8 de caminar de un personaje.
    // prefijo = ruta + nombre comun, por ejemplo "assets/Jugadores/Zombie/character_zombie_"
    void CargarCaminar(const char* prefijo) {
        reposo = LoadTexture(TextFormat("%sbehindBack.png", prefijo));
        for (int i = 0; i < 8; i++) {
            caminar[i] = LoadTexture(TextFormat("%swalk%d.png", prefijo, i));
        }
    }

public:
    Personaje(float x, float y, float velocidad, float tamano) {
        this->posicion = { x, y };
        this->origin = { 0.0f, 0.0f };
        this->velocidad = velocidad;
        this->tamano = tamano;
        frameActual = 0;
        tiempoAnimacion = 0.0f;
        duracionFrame = 0.10f;
        mirandoIzquierda = false;
        moviendose = false;
        source = { 0.0f, 0.0f, 0.0f, 0.0f };
        dest = { 0.0f, 0.0f, tamano, tamano };
    }
    virtual ~Personaje() {}

    // ---- lo que cada hijo DEBE definir (polimorfismo) ----
    virtual void CargarTexturas() = 0;
    virtual void Mover(float dt) = 0;

    // ---- comportamiento comun (los hijos pueden redefinirlo) ----
    virtual void ActualizarAnimacion(float dt) {
        dest = { posicion.x, posicion.y, tamano, tamano };
        source = { 0, 0, (float)caminar[frameActual].width, (float)caminar[frameActual].height };

        if (moviendose == true) {
            origin = { 0.0f, 0.0f };
            tiempoAnimacion += dt;
            if (mirandoIzquierda == true) {
                source.width = -source.width;   // efecto espejo
            }
            if (tiempoAnimacion >= duracionFrame) {
                frameActual = (frameActual + 1) % 8;
                tiempoAnimacion = 0.0f;
            }
        } else {
            frameActual = 0;
            tiempoAnimacion = 0.0f;
        }
    }

    virtual void Dibujar() {
        if (moviendose == true) {
            DrawTexturePro(caminar[frameActual], source, dest, origin, 0.0f, WHITE);
        } else {
            DrawTexturePro(reposo, source, dest, origin, 0.0f, WHITE);
        }
    }

    virtual void LiberarRecursos() {
        for (int i = 0; i < 8; i++) {
            UnloadTexture(caminar[i]);
        }
        UnloadTexture(reposo);
    }

    // ---- datos que necesitan los demas (enemigos, colisiones, BFS) ----
    Vector2 ObtenerPosicion() const { return posicion; }
    Vector2 ObtenerCentro() const { return { posicion.x + tamano / 2.0f, posicion.y + tamano / 2.0f }; }
    float ObtenerTamano() const { return tamano; }
    Rectangle ObtenerHitbox() const { return { posicion.x, posicion.y, tamano, tamano }; }
};