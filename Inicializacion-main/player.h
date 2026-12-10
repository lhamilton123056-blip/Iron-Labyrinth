#pragma once
#include <raylib.h>
#include "personaje.h"
#include "nivel.h"

// Jugador: hereda de Personaje (posicion, velocidad, caminar, reposo, animacion de caminar)
// y agrega lo propio del jugador: teclado, correr, atacar y recoger.
class Jugador : public Personaje {
private:
    Texture2D ataque[3];
    bool ultimaMiradaIzquierda;   // recuerda hacia donde miro por ultima vez
    int direccionGolpe;

    float velocidadExtra;         // hace al monito  mas rapido con Q

    bool atacando;
    float tiempoAtaque;           // cuanto lleva dando el golpe
    float duracionAtaque;         // cuanto dura el golpe completo
    int frameAtaque;

    bool quiereRecoger;           // true solo encuando el monito quiera recoger algo con R
    float alcanceInteraccion;     // que tan lejos alcanza a tomar las cosas el monito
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
    Rectangle ObtenerZonaInteraccion() const;
    void Chocar(const Nivel& nivel);
    Rectangle CajaDeChoque() const;
};

inline Jugador::Jugador(double x, double y, double velocidad)
    : Personaje((float)x, (float)y, (float)velocidad, 65.0f, 5) {   // 5 de vida
    ultimaMiradaIzquierda = false;
    direccionGolpe = 0;

    velocidadExtra = 2.3f;

    atacando = false;
    tiempoAtaque = 0.0f;
    duracionAtaque = 0.30f;      // el golpe dura 0.3 segundos
    frameAtaque = 0;

    quiereRecoger = false;
    alcanceInteraccion = 20.0f;
    xAntes = (float)x;
    yAntes = (float)y;
}


inline void Jugador::CargarTexturas() {
    CargarCaminar("assets/Jugadores/Protagonista1/character_malePerson_");   // reposo + caminar

    ataque[0] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack0.png");
    ataque[1] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack1.png");
    ataque[2] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack2.png");
}

inline void Jugador::Mover(float dt) {
    xAntes = posicion.x; 
    yAntes = posicion.y;
    ActualizarInmunidad(dt);
    if (!vivo) {                 // si murio, ya no responde al teclado
        moviendose = false;
        return;
    }
    moviendose = false;
    mirandoIzquierda = false;
    quiereRecoger = IsKeyPressed(KEY_E);
    if (IsKeyDown(KEY_UP)) direccionGolpe = 2;
    if (IsKeyDown(KEY_DOWN)) direccionGolpe = 3;
    if (IsKeyDown(KEY_LEFT)) direccionGolpe = 1;
    if (IsKeyDown(KEY_RIGHT)) direccionGolpe = 0;

    if (IsKeyDown(KEY_W) && atacando == false) {
        atacando = true;
        tiempoAtaque = 0.0f;
    }
    // Mientras golpea, el cronometro avanza y el monito se queda quieto
    if (atacando == true) {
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
    if (atacando == true) {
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
        if (ultimaMiradaIzquierda == true) {
            source.width = -source.width;
        }
        origin = {0.0f, 0.0f};
        return;
    }
    // Si no ataca, la animacion de caminar es la de la clase base
    Personaje::ActualizarAnimacion(dt);
}

inline void Jugador::Dibujar() {
    if (atacando == true) {
        DrawTexturePro(ataque[frameAtaque], source, dest, origin, 0.0f, ColorTinte());
    } else {
        Personaje::Dibujar();
    }
}

inline void Jugador::LiberarRecursos() {
    UnloadTexture(ataque[0]);
    UnloadTexture(ataque[1]);
    UnloadTexture(ataque[2]);
    Personaje::LiberarRecursos();   // caminar y reposo
}

inline bool Jugador::EstaAtacando() const {
    return atacando;
}

inline Rectangle Jugador::CajaDeChoque() const {
    return { posicion.x + 17.0f, posicion.y + 35.0f, 31.0f, 28.0f };
}

inline Rectangle Jugador::ObtenerZonaAtaque() const {
    float largo = 40.0f;   // que tan lejos llega el golpe
    if (direccionGolpe == 1) return { posicion.x - largo, posicion.y, largo, tamano };    
    if (direccionGolpe == 2) return { posicion.x, posicion.y - largo, tamano, largo };    
    if (direccionGolpe == 3) return { posicion.x, posicion.y + tamano, tamano, largo };   
    return { posicion.x + tamano, posicion.y, largo, tamano };                            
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