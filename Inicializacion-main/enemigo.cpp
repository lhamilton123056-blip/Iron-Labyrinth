#include "enemigo.h"
#include "conversion.h"   // PixelACasilla, CasillaAPixel y TAM_CASILLA (via nivel.h)
#include <cmath>
#include <string>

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

    atacando = false;
    tiempoAtaque = 0.0f;
    duracionAtaque = 0.30f;      // el golpe dura 0.3 segundos
    frameAtaque = 0;
    ataqueIzquierda = false;
}

const char* Enemigo::PrefijoSprites() const {
    return "assets/Jugadores/Zombie/character_zombie_";
}

void Enemigo::CargarTexturas() {
    std::string base = PrefijoSprites();
    CargarCaminar(base.c_str());   // reposo + caminar
    for (int i = 0; i < 3; i++) {
        ataque[i] = LoadTexture(TextFormat("%sattack%d.png", base.c_str(), i));
    }
}

// El zombie "piensa" persiguiendo al jugador. Los hijos lo redefinen.
void Enemigo::Pensar(const Mapa& mapa, Casilla casillaJugador) {
    Perseguir(mapa, casillaJugador);
}

// Ruta completa hasta una casilla exacta (a diferencia de Perseguir, no se queda al lado)
void Enemigo::IrA(const Mapa& mapa, Casilla destino) {
    if (!EstaAlineado()) return;
    AsignarRuta(BuscarRutaBFS(mapa, GetCasilla(), destino));
}

void Enemigo::OlvidarObjetivo() {
    tieneObjetivo = false;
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
    if (!vivo || atacando || !TieneRuta()) return;   // mientras golpea se queda quieto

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
// Vuelve a empezar: ademas de lo de Personaje (posicion, vida), olvida su ruta y su golpe
void Enemigo::Reiniciar() {
    Personaje::Reiniciar();
    ruta.clear();
    indiceRuta = 0;
    ultimoObjetivo = {-1, -1};
    tieneObjetivo = false;
    atacando = false;
    tiempoAtaque = 0.0f;
    tiempoParaAtacar = 0.6f;   // igual que al aparecer: un momento antes de golpear
}

void Enemigo::RecibirDano(int cantidad) {
    Personaje::RecibirDano(cantidad);
    if (!vivo) {
        ruta.clear();
    }
}

void Enemigo::Dibujar() {
    if (!vivo) return;
    if (atacando) {
        DrawTexturePro(ataque[frameAtaque], source, dest, origin, 0.0f, ColorTinte());
    } else {
        Personaje::Dibujar();   // sprite (rojo si acaba de recibir un golpe)
    }

    float separacion = 2.0f;
    int barras = 3;                       
    int barrasEncendidas = (vida + 3) / 4;   // cada 4 golpes se apaga una barra
    float ancho = (tamano - (barras - 1) * separacion) / barras;
   for (int i = 0; i < barras; i++) {
    float x = posicion.x + i * (ancho + separacion);
    Color color = DARKGRAY;              
    if (i < barrasEncendidas) {
        color = RED;                    
    }
    DrawRectangle((int)x, (int)(posicion.y - 9), (int)ancho, 6, color);
}
    
}

// Ataque cuerpo a cuerpo: si el objetivo toca la zona de ataque del zombie (su hitbox un poco
// agrandada) y ya paso la espera, le quita vida con RecibirDano (que ya trae su inmunidad).
void Enemigo::Atacar(Personaje& objetivo, float dt) {
    // El cronometro del golpe avanza hasta que termina la animacion
    if (atacando) {
        tiempoAtaque += dt;
        if (tiempoAtaque >= duracionAtaque) atacando = false;
    }
    if (!vivo || !objetivo.EstaVivo()) return;

    if (tiempoParaAtacar > 0.0f) tiempoParaAtacar -= dt;

    const float ALCANCE = 10.0f;   // cuanto se extiende su zona de ataque alrededor del cuerpo
    Rectangle zona = { posicion.x - ALCANCE, posicion.y - ALCANCE, tamano + 2 * ALCANCE, tamano + 2 * ALCANCE };

    if (tiempoParaAtacar <= 0.0f && CheckCollisionRecs(zona, objetivo.ObtenerHitbox())) {
        objetivo.RecibirDano(danoAtaque);
        tiempoParaAtacar = esperaAtaque;

        // arranca la animacion del golpe, mirando hacia el objetivo
        atacando = true;
        tiempoAtaque = 0.0f;
        ataqueIzquierda = objetivo.ObtenerCentro().x < ObtenerCentro().x;
    }
}

bool Enemigo::EstaAtacando() const {
    return atacando;
}

void Enemigo::ActualizarAnimacion(float dt) {
    if (atacando) {
        dest = { posicion.x, posicion.y, tamano, tamano };
        frameAtaque = (int)(tiempoAtaque / (duracionAtaque / 3.0f));
        if (frameAtaque > 2) frameAtaque = 2;
        source = { 0, 0, (float)ataque[frameAtaque].width, (float)ataque[frameAtaque].height };
        if (ataqueIzquierda) source.width = -source.width;   // efecto espejo
        origin = { 0.0f, 0.0f };
        return;
    }
    Personaje::ActualizarAnimacion(dt);   // caminar o reposo
}

void Enemigo::LiberarRecursos() {
    for (int i = 0; i < 3; i++) {
        UnloadTexture(ataque[i]);
    }
    Personaje::LiberarRecursos();   // caminar y reposo
}