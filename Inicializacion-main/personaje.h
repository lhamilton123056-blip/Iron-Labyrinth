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

    // ---- vida (la heredan Jugador y Enemigo) ----
    int vida;                  // vida actual
    int vidaMaxima;
    bool vivo;
    float tiempoInmune;        // tiempo que le queda de inmunidad despues de un golpe
    float duracionInmunidad;
    float multiplicadorDano;
    float tiempoResistencia;
    float danoAcumulado;
    Vector2 posicionInicial;   // cuanto dura la inmunidad tras recibir un golpe

    // Los hijos la llaman en su Mover() para que la inmunidad se vaya acabando
    void ActualizarInmunidad(float dt) {
        if (tiempoInmune > 0.0f) tiempoInmune -= dt;
        if (tiempoResistencia > 0.0f) {
            tiempoResistencia -= dt;
            if (tiempoResistencia <= 0.0f) { multiplicadorDano = 1.0f; }
        }
    }
    // Rojo mientras es inmune (acaba de recibir un golpe), blanco normal
    Color ColorTinte() const {
        return (tiempoInmune > 0.0f) ? RED : WHITE;
    }

    // Carga la imagen de reposo y las 8 de caminar de un personaje.
    // prefijo = ruta + nombre comun, por ejemplo "assets/Jugadores/Zombie/character_zombie_"
    void CargarCaminar(const char* prefijo) {
        reposo = LoadTexture(TextFormat("%sbehindBack.png", prefijo));
        for (int i = 0; i < 8; i++) {
            caminar[i] = LoadTexture(TextFormat("%swalk%d.png", prefijo, i));
        }
    }

public:
    Personaje(float x, float y, float velocidad, float tamano, int vida = 1) {
        this->posicion = { x, y };
        posicionInicial = { x, y };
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

        this->vida = vida;
        vidaMaxima = vida;
        vivo = true;
        tiempoInmune = 0.0f;
        duracionInmunidad = 0.5f;
        multiplicadorDano = 1.0f;
        tiempoResistencia = 0.0f;
        danoAcumulado = 0.0f;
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
        if (!vivo) return;   // un personaje muerto ya no se dibuja
        if (moviendose == true) {
            DrawTexturePro(caminar[frameActual], source, dest, origin, 0.0f, ColorTinte());
        } else {
            DrawTexturePro(reposo, source, dest, origin, 0.0f, ColorTinte());
        }
    }

    // Resta vida. Despues de un golpe es inmune un rato, asi un mismo golpe (que dura
    // varios cuadros) no lo mata de una vez. Si la vida llega a 0, muere.
    virtual void RecibirDano(int cantidad) {
        if (!vivo || tiempoInmune > 0.0f) return;
        danoAcumulado += cantidad * multiplicadorDano;
        int danoReal = (int)danoAcumulado;
        danoAcumulado -= danoReal;
        vida -= danoReal;
        tiempoInmune = duracionInmunidad;
        if (vida <= 0) {
            vida = 0;
            vivo = false;
            moviendose = false;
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

    // Barra de vida por segmentos: una barrita por cada punto de vida maxima.
    // Las que se pierden quedan vacias (oscuras). La usan el jugador (en pantalla) y los
    // enemigos (encima del sprite), asi se ven iguales.
    void DibujarBarraVida(float x, float y, float anchoSegmento, float alto, float separacion) const {
        for (int i = 0; i < vidaMaxima; i++) {
            Rectangle r = { x + i * (anchoSegmento + separacion), y, anchoSegmento, alto };
            DrawRectangleRec(r, (i < vida) ? RED : DARKGRAY);
            DrawRectangleLinesEx(r, 1.0f, BLACK);
        }
    }

    bool EstaVivo() const { return vivo; }
    void Curar(int cantidad) {  
        if (!vivo) return;
        vida += cantidad;
        if (vida > vidaMaxima) vida = vidaMaxima;
    }
    void ActivarResistencia(float duracionSegundos, float multiplicador) {
        multiplicadorDano = multiplicador;
        tiempoResistencia = duracionSegundos;
    }

    virtual void Reiniciar() {
    posicion = posicionInicial;  
    vida = vidaMaxima;            
    vivo = true;
    tiempoInmune = 0.0f;
    multiplicadorDano = 1.0f;
    tiempoResistencia = 0.0f;
    danoAcumulado = 0.0f;
    moviendose = false;
}
    bool EstaInmune() const { return tiempoInmune > 0.0f; }   // acaba de recibir un golpe
    int ObtenerVida() const { return vida; }
    int ObtenerVidaMaxima() const { return vidaMaxima; }
};