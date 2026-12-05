#include "enemigo.h"
#include "conversion.h"   // PixelACasilla, CasillaAPixel y TAM_CASILLA (via nivel.h)
#include <cmath>

// Distancia para que el sprite quede centrado dentro de una casilla
static const float MARGEN_ENEMIGO = (TAM_CASILLA - TAM_ENEMIGO) / 2.0f;

// x, y = esquina superior izquierda de la CASILLA donde aparece el enemigo
Enemigo::Enemigo(float x, float y, float velocidad, int vida)
    : Personaje(x + MARGEN_ENEMIGO, y + MARGEN_ENEMIGO, velocidad, TAM_ENEMIGO) {
    indiceRuta = 0;
    ultimoObjetivo = {-1, -1};
    tieneObjetivo = false;

    this->vida = vida;
    vidaMaxima = vida;
    vivo = true;
    tiempoInmune = 0.0f;
}

void Enemigo::CargarTexturas() {
    CargarCaminar("assets/Jugadores/Zombie/character_zombie_");   // reposo + caminar
}

// Guarda la ruta que calculo el BFS y empieza a seguirla desde su primera casilla
void Enemigo::AsignarRuta(const std::vector<Casilla>& nuevaRuta) {
    ruta = nuevaRuta;
    indiceRuta = 0;
}

bool Enemigo::TieneRuta() const {
    return !ruta.empty();
}

// Casilla donde esta el enemigo, segun el centro de su sprite
Casilla Enemigo::GetCasilla() const {
    Vector2 c = ObtenerCentro();
    return PixelACasilla(c.x, c.y);
}

// true si el sprite esta exactamente centrado en su casilla
bool Enemigo::EstaAlineado() const {
    float x, y;
    CasillaAPixel(GetCasilla(), x, y);
    return std::fabs(posicion.x - (x + MARGEN_ENEMIGO)) < 0.5f &&
           std::fabs(posicion.y - (y + MARGEN_ENEMIGO)) < 0.5f;
}

void Enemigo::Perseguir(const Mapa& mapa, Casilla objetivo) {
    if (!vivo) return;
    if (!EstaAlineado()) return;   // no cambiamos de ruta a medio camino entre casillas

    bool cambio = !tieneObjetivo || objetivo.fila != ultimoObjetivo.fila || objetivo.col != ultimoObjetivo.col;
    if (cambio) {
        std::vector<Casilla> camino = BuscarRutaBFS(mapa, GetCasilla(), objetivo);
        // Quitamos la ultima casilla (la del jugador): el zombie se queda a su lado, no encima
        if (!camino.empty()) camino.pop_back();
        AsignarRuta(camino);
        ultimoObjetivo = objetivo;
        tieneObjetivo = true;
    }
}

// Avanza hacia la siguiente casilla de la ruta, un eje a la vez (nunca en diagonal),
// asi no se mete en las paredes de las esquinas.
void Enemigo::Mover(float dt) {
    if (tiempoInmune > 0.0f) tiempoInmune -= dt;   // la inmunidad tras un golpe se va acabando
    moviendose = false;
    if (!vivo || !TieneRuta()) return;

    // Punto de destino: la casilla actual de la ruta, con el sprite centrado en ella
    float objetivoX, objetivoY;
    CasillaAPixel(ruta[indiceRuta], objetivoX, objetivoY);
    objetivoX += MARGEN_ENEMIGO;
    objetivoY += MARGEN_ENEMIGO;

    float dx = objetivoX - posicion.x;
    float dy = objetivoY - posicion.y;
    float paso = velocidad * dt;
    moviendose = true;

    if (std::fabs(dx) > 0.001f) {
        if (std::fabs(dx) <= paso) posicion.x = objetivoX;      // llega justo
        else posicion.x += (dx > 0 ? paso : -paso);
        mirandoIzquierda = (dx < 0);
    } else if (std::fabs(dy) > 0.001f) {
        if (std::fabs(dy) <= paso) posicion.y = objetivoY;
        else posicion.y += (dy > 0 ? paso : -paso);
    }

    // Si ya llego a la casilla, pasa a la siguiente; si era la ultima, termina la ruta
    if (std::fabs(objetivoX - posicion.x) <= 0.001f && std::fabs(objetivoY - posicion.y) <= 0.001f) {
        indiceRuta++;
        if (indiceRuta >= ruta.size()) {
            ruta.clear();
            indiceRuta = 0;
            moviendose = false;
        }
    }
}

// Resta vida. Despues de un golpe es inmune medio segundo, asi un solo ataque
// (que dura varios cuadros) no lo mata de golpe.
void Enemigo::RecibirDano(int cantidad) {
    if (!vivo || tiempoInmune > 0.0f) return;
    vida -= cantidad;
    tiempoInmune = 0.5f;
    if (vida <= 0) {
        vida = 0;
        vivo = false;       // muerto: ya no se mueve ni se dibuja
        ruta.clear();
        moviendose = false;
    }
}

bool Enemigo::EstaVivo() const {
    return vivo;
}

int Enemigo::ObtenerVida() const {
    return vida;
}

void Enemigo::Dibujar() {
    if (!vivo) return;

    // Se pone rojo mientras es inmune (acaba de recibir un golpe)
    Color tinte = (tiempoInmune > 0.0f) ? RED : WHITE;
    if (moviendose == true) {
        DrawTexturePro(caminar[frameActual], source, dest, origin, 0.0f, tinte);
    } else {
        DrawTexturePro(reposo, source, dest, origin, 0.0f, tinte);
    }

    // Barra de vida encima del zombie
    float relleno = tamano * ((float)vida / (float)vidaMaxima);
    DrawRectangle((int)posicion.x, (int)posicion.y - 7, (int)tamano, 5, DARKGRAY);
    DrawRectangle((int)posicion.x, (int)posicion.y - 7, (int)relleno, 5, RED);
}