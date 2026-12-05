#include "enemigo.h"
#include "conversion.h"   // PixelACasilla, CasillaAPixel y TAM_CASILLA (via nivel.h)
#include <cmath>

// Distancia para que el sprite quede centrado dentro de una casilla
static const float MARGEN_ENEMIGO = (TAM_CASILLA - TAM_ENEMIGO) / 2.0f;

// x, y = esquina superior izquierda de la CASILLA donde aparece el enemigo
Enemigo::Enemigo(float x, float y, float velocidad, int vida)
    : Personaje(x + MARGEN_ENEMIGO, y + MARGEN_ENEMIGO, velocidad, TAM_ENEMIGO, vida) {
    indiceRuta = 0;
    ultimoObjetivo = {-1, -1};
    tieneObjetivo = false;

    danoAtaque = 1;
    esperaAtaque = 1.0f;         // un golpe por segundo
    tiempoParaAtacar = 0.6f;     // el primer golpe tarda un poco, para que el jugador reaccione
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
    ActualizarInmunidad(dt);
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

// La vida y la inmunidad son de Personaje. Aqui solo se agrega que, al morir, deja la ruta.
void Enemigo::RecibirDano(int cantidad) {
    Personaje::RecibirDano(cantidad);
    if (!vivo) {
        ruta.clear();
    }
}

void Enemigo::Dibujar() {
    if (!vivo) return;
    Personaje::Dibujar();   // sprite (rojo si acaba de recibir un golpe)

    // Barra de vida encima del zombie: las mismas barritas que el jugador, ajustadas a su ancho
    float separacion = 2.0f;
    float ancho = (tamano - (vidaMaxima - 1) * separacion) / vidaMaxima;
    DibujarBarraVida(posicion.x, posicion.y - 9, ancho, 6.0f, separacion);
}

// Ataque cuerpo a cuerpo: si el objetivo toca la zona de ataque del zombie (su hitbox un poco
// agrandada) y ya paso la espera, le quita vida con RecibirDano (que ya trae su inmunidad).
void Enemigo::Atacar(Personaje& objetivo, float dt) {
    if (!vivo || !objetivo.EstaVivo()) return;

    if (tiempoParaAtacar > 0.0f) tiempoParaAtacar -= dt;

    const float ALCANCE = 10.0f;   // cuanto se extiende su zona de ataque alrededor del cuerpo
    Rectangle zona = { posicion.x - ALCANCE, posicion.y - ALCANCE, tamano + 2 * ALCANCE, tamano + 2 * ALCANCE };

    if (tiempoParaAtacar <= 0.0f && CheckCollisionRecs(zona, objetivo.ObtenerHitbox())) {
        objetivo.RecibirDano(danoAtaque);
        tiempoParaAtacar = esperaAtaque;
    }
}