#pragma once
#include <raylib.h>
#include "personaje.h"
#include "nivel.h"

class Jugador : public Personaje {
private:
    Texture2D ataque[3];
    bool ultimaMiradaIzquierda;
    int direccionGolpe; // 0 = derecha, 1 = izquierda, 2 = arriba, 3 = abajo

    float velocidadExtra;

    bool atacando;
    float tiempoAtaque;
    float duracionAtaque;
    int frameAtaque;

    bool quiereRecoger;
    bool quiereCurarse;
    bool quiereResistencia;
    float alcanceInteraccion;
    float xAntes;
    float yAntes;

public:
    Jugador(double, double, double);
    void CargarTexturas() override;
    void Mover(float) override;
    void ActualizarAnimacion(float) override;
    void Dibujar() override;
    void LiberarRecursos() override;

    bool EstaAtacando() const;
    Rectangle ObtenerZonaAtaque() const;
    bool QuiereRecoger() const;
    bool QuiereCurarse() const { return quiereCurarse; }
    bool QuiereResistencia() const { return quiereResistencia; }
    Rectangle ObtenerZonaInteraccion() const;
    void Chocar(const Nivel& nivel);
    void DeshacerMovimiento() {
        posicion.x = xAntes;
        posicion.y = yAntes;
    }
    Rectangle CajaDeChoque() const;
};

inline Jugador::Jugador(double x, double y, double velocidad)
    : Personaje((float)x, (float)y, (float)velocidad, 65.0f, 5) {
    ultimaMiradaIzquierda = false;
    direccionGolpe = 0;

    velocidadExtra = 2.3f;

    atacando = false;
    tiempoAtaque = 0.0f;
    duracionAtaque = 0.30f;
    frameAtaque = 0;

    quiereRecoger = false;
    quiereCurarse = false;
    quiereResistencia = false;
    alcanceInteraccion = 20.0f;
    xAntes = (float)x;
    yAntes = (float)y;
}

inline void Jugador::CargarTexturas() {
    CargarCaminar("assets/Jugadores/Protagonista1/character_malePerson_");

    ataque[0] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack0.png");
    ataque[1] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack1.png");
    ataque[2] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack2.png");
}

inline void Jugador::Mover(float dt) {
    xAntes = posicion.x;
    yAntes = posicion.y;
    ActualizarInmunidad(dt);
    if (!vivo) {
        moviendose = false;
        return;
    }

    moviendose = false;
    mirandoIzquierda = false;
    quiereRecoger = IsKeyPressed(KEY_E);
    quiereCurarse = IsKeyPressed(KEY_R);
    quiereResistencia = IsKeyPressed(KEY_T);

    // Actualiza direccionGolpe con la última flecha presionada en las 4 direcciones
    if (IsKeyPressed(KEY_RIGHT)) direccionGolpe = 0;
    if (IsKeyPressed(KEY_LEFT))  direccionGolpe = 1;
    if (IsKeyPressed(KEY_UP))    direccionGolpe = 2;
    if (IsKeyPressed(KEY_DOWN))  direccionGolpe = 3;

    bool actualSigueApretada = (direccionGolpe == 0 && IsKeyDown(KEY_RIGHT)) ||
                               (direccionGolpe == 1 && IsKeyDown(KEY_LEFT))  ||
                               (direccionGolpe == 2 && IsKeyDown(KEY_UP))    ||
                               (direccionGolpe == 3 && IsKeyDown(KEY_DOWN));

    if (!actualSigueApretada) {
        if (IsKeyDown(KEY_RIGHT))     direccionGolpe = 0;
        else if (IsKeyDown(KEY_LEFT)) direccionGolpe = 1;
        else if (IsKeyDown(KEY_UP))   direccionGolpe = 2;
        else if (IsKeyDown(KEY_DOWN)) direccionGolpe = 3;
    }

    if (IsKeyDown(KEY_W) && !atacando) {
        atacando = true;
        tiempoAtaque = 0.0f;
    }

    if (atacando) {
        tiempoAtaque += dt;
        if (tiempoAtaque >= duracionAtaque) {
            if (IsKeyDown(KEY_W)) {
                tiempoAtaque = 0.0f;
            } else {
                atacando = false;
            }
        }
        return;
    }

    float rapidez = velocidad;
    if (IsKeyDown(KEY_Q)) {
        rapidez = velocidad * velocidadExtra;
    }

    if (IsKeyDown(KEY_UP)) {
        moviendose = true;
        posicion.y -= rapidez * dt;
    }
    if (IsKeyDown(KEY_DOWN)) {
        moviendose = true;
        posicion.y += rapidez * dt;
    }
    if (IsKeyDown(KEY_LEFT)) {
        moviendose = true;
        posicion.x -= rapidez * dt;
        mirandoIzquierda = true;
        ultimaMiradaIzquierda = true;
    }
    if (IsKeyDown(KEY_RIGHT)) {
        moviendose = true;
        posicion.x += rapidez * dt;
        ultimaMiradaIzquierda = false;
    }
}

inline void Jugador::Chocar(const Nivel& nivel) {
    if (nivel.ChocaConPared(CajaDeChoque())) {
        posicion.x = xAntes;
        posicion.y = yAntes;
    }
}

inline void Jugador::ActualizarAnimacion(float dt) {
    if (atacando) {
        dest = { posicion.x, posicion.y, tamano, tamano };
        frameAtaque = (int)(tiempoAtaque / (duracionAtaque / 3.0f));
        if (frameAtaque > 2) {
            frameAtaque = 2;
        }
        source = {
            0,
            0,
            (float)ataque[frameAtaque].width,
            (float)ataque[frameAtaque].height
        };
        if (ultimaMiradaIzquierda) {
            source.width = -source.width;
        }
        origin = {0.0f, 0.0f};
        return;
    }
    Personaje::ActualizarAnimacion(dt);
}

inline void Jugador::Dibujar() {
    if (atacando) {
        DrawTexturePro(ataque[frameAtaque], source, dest, origin, 0.0f, ColorTinte());
    } else {
        Personaje::Dibujar();
    }
}

inline void Jugador::LiberarRecursos() {
    UnloadTexture(ataque[0]);
    UnloadTexture(ataque[1]);
    UnloadTexture(ataque[2]);
    Personaje::LiberarRecursos();
}

inline bool Jugador::EstaAtacando() const {
    return atacando;
}

inline Rectangle Jugador::CajaDeChoque() const {
    return { posicion.x + 17.0f, posicion.y + 35.0f, 31.0f, 28.0f };
}

inline Rectangle Jugador::ObtenerZonaAtaque() const {
    float largo = 56.0f;
    if (direccionGolpe == 1) return { posicion.x - largo, posicion.y, largo, tamano };           // izquierda
    if (direccionGolpe == 2) return { posicion.x, posicion.y - largo, tamano, largo };           // arriba
    if (direccionGolpe == 3) return { posicion.x, posicion.y + tamano, tamano, largo };          // abajo
    return { posicion.x + tamano, posicion.y, largo, tamano };                                  // derecha (0)
}

inline bool Jugador::QuiereRecoger() const {
    return quiereRecoger;
}

inline Rectangle Jugador::ObtenerZonaInteraccion() const {
    return {
        posicion.x - alcanceInteraccion,
        posicion.y - alcanceInteraccion,
        tamano + 2.0f * alcanceInteraccion,
        tamano + 2.0f * alcanceInteraccion
    };
}