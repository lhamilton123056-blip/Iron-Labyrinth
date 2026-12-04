#pragma once
#include <raylib.h>

class Jugador {
private:
    Vector2 posicion;
    Vector2 origin;
    float velocidad;
    Texture2D caminar[8];
    Texture2D ataque[3];
    Texture2D reposo;
    Rectangle source;
    Rectangle dest;
    int frameActual;
    float tiempoAnimacion;
    float duracionFrame;
    bool mirandoIzquierda;        // true solo mientras camina hacia la izquierda
    bool ultimaMiradaIzquierda;   // recuerda hacia donde miro por ultima vez
    bool moviendose;

    float velocidadExtra;         // hace al monito  mas rapido con Q

    bool atacando;
    float tiempoAtaque;           // cuanto lleva dando el golpe
    float duracionAtaque;         // cuanto dura el golpe completo
    int frameAtaque;             

    bool quiereRecoger;           // true solo encuando el monito quiera recoger algo con R
    float alcanceInteraccion;     // que tan lejos alcanza a tomar las cosas el monito

public:
    Jugador(double, double, double);
    void CargarTexturas();
    void Mover(float);
    void ActualizarAnimacion(float);
    void Dibujar();
    void LiberarRecursos();

    bool EstaAtacando() const;
    Rectangle ObtenerZonaAtaque() const;
    bool QuiereRecoger() const;
    Rectangle ObtenerZonaInteraccion() const;
};

inline Jugador::Jugador(double x, double y, double velocidad) {
    this->posicion.x = x;
    this->posicion.y = y;
    this->velocidad = velocidad;

    frameActual = 0;
    tiempoAnimacion = 0.0f;
    mirandoIzquierda = false;
    ultimaMiradaIzquierda = false;
    moviendose = false;
    duracionFrame = 0.10f;

    velocidadExtra = 2.3f;    

    atacando = false;
    tiempoAtaque = 0.0f;
    duracionAtaque = 0.30f;      // el golpe dura 0.3 segundos
    frameAtaque = 0;

    quiereRecoger = false;
    alcanceInteraccion = 20.0f;

    source = {0.0f, 0.0f, 0.0f, 0.0f};
    dest = {0.0f, 0.0f, 65.0f, 65.0f};
    origin = {0.0f, 0.0f};
}

inline void Jugador::CargarTexturas() {
    reposo = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_behindBack.png");
    caminar[0] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk0.png");
    caminar[1] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk1.png");
    caminar[2] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk2.png");
    caminar[3] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk3.png");
    caminar[4] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk4.png");
    caminar[5] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk5.png");
    caminar[6] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk6.png");
    caminar[7] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk7.png");

    ataque[0] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack0.png");
    ataque[1] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack1.png");
    ataque[2] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_attack2.png");
}

inline void Jugador::Mover(float dt) {
    moviendose = false;
    mirandoIzquierda = false;
    quiereRecoger = IsKeyPressed(KEY_R); 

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
    if (atacando == true) {
        tiempoAtaque += dt;
        if (tiempoAtaque >= duracionAtaque) {
            atacando = false;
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

inline void Jugador::ActualizarAnimacion(float dt) {
    dest = {
        posicion.x,
        posicion.y,
        65.0f,
        65.0f
    };

    if (atacando == true) {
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

    source = {
        0,
        0,
        (float)caminar[frameActual].width,
        (float)caminar[frameActual].height
    };

    if (moviendose == true) {
        origin = {0.0f, 0.0f};
        tiempoAnimacion += dt;
        if (mirandoIzquierda == true) {
            source.width = -source.width;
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

inline void Jugador::Dibujar() {
    if (atacando == true) {
        DrawTexturePro(ataque[frameAtaque], source, dest, origin, 0.0f, WHITE);
    } else if (moviendose == true) {
        DrawTexturePro(caminar[frameActual], source, dest, origin, 0.0f, WHITE);
    } else {
        DrawTexturePro(reposo, source, dest, origin, 0.0f, WHITE);
    }
}

inline void Jugador::LiberarRecursos() {
    UnloadTexture(caminar[0]);
    UnloadTexture(caminar[1]);
    UnloadTexture(caminar[2]);
    UnloadTexture(caminar[3]);
    UnloadTexture(caminar[4]);
    UnloadTexture(caminar[5]);
    UnloadTexture(caminar[6]);
    UnloadTexture(caminar[7]);
    UnloadTexture(ataque[0]);
    UnloadTexture(ataque[1]);
    UnloadTexture(ataque[2]);
    UnloadTexture(reposo);
}

inline bool Jugador::EstaAtacando() const {
    return atacando;
}

inline Rectangle Jugador::ObtenerZonaAtaque() const {
    float anchoGolpe = 40.0f;
    float x = posicion.x + 65.0f;
    if (ultimaMiradaIzquierda == true) {
        x = posicion.x - anchoGolpe;
    }
    return { x, posicion.y, anchoGolpe, 65.0f };
}

inline bool Jugador::QuiereRecoger() const {
    return quiereRecoger;
}

inline Rectangle Jugador::ObtenerZonaInteraccion() const {
    return {
        posicion.x - alcanceInteraccion,
        posicion.y - alcanceInteraccion,
        65.0f + 2.0f * alcanceInteraccion,
        65.0f + 2.0f * alcanceInteraccion
    };
}