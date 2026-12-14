#include "robot.h"
#include "conversion.h"   // PixelACasilla
#include <cstdlib>

Robot::Robot(float x, float y, float velocidad, int vida, const std::vector<Casilla>& puntosPatrulla, int radioVision)
    : Enemigo(x, y, velocidad, vida) {
    estado = Estado::PATRULLA;
    indicePunto = 0;
    this->radioVision = radioVision;

    // El recorrido empieza en la casilla donde aparece y sigue por los puntos de patrulla
    puntos.push_back(PixelACasilla(x + 1.0f, y + 1.0f));
    for (const Casilla& p : puntosPatrulla) puntos.push_back(p);
}

const char* Robot::PrefijoSprites() const {
    return "assets/Jugadores/Robot_malo/character_robot_";
}

Robot::Estado Robot::ObtenerEstado() const {
    return estado;
}

// Estados:  PATRULLA --(jugador a <= radioVision pasos)--> PERSIGUE
//           PERSIGUE --(jugador a mas de radioVision pasos)--> PATRULLA
void Robot::Pensar(const Mapa& mapa, Casilla casillaJugador) {
    if (!EstaVivo() || !EstaAlineado()) return;   // decide solo al estar centrado en una casilla

    Casilla yo = GetCasilla();

    // "Ve" al jugador si el camino mas corto hasta el (el BFS) es corto
    std::vector<Casilla> camino = BuscarRutaBFS(mapa, yo, casillaJugador);
    bool loVe = !camino.empty() && (int)camino.size() - 1 <= radioVision;

    if (loVe) {
        if (estado != Estado::PERSIGUE) {          // acaba de verlo
            estado = Estado::PERSIGUE;
            AsignarRuta(std::vector<Casilla>());   // deja la ruta de patrulla
            OlvidarObjetivo();
        }
        Perseguir(mapa, casillaJugador);
        return;
    }

    if (estado == Estado::PERSIGUE) {              // lo perdio de vista: vuelve a patrullar
        estado = Estado::PATRULLA;
        AsignarRuta(std::vector<Casilla>());
    }

    // PATRULLA: cuando termina una ruta, va al siguiente punto del recorrido
    if (!TieneRuta()) {
        if (yo.fila == puntos[indicePunto].fila && yo.col == puntos[indicePunto].col) {
            indicePunto = (indicePunto + 1) % puntos.size();   // ya llego: toca el siguiente
        }
        IrA(mapa, puntos[indicePunto]);
    }
}

void Robot::Reiniciar() {
    Enemigo::Reiniciar();
    estado = Estado::PATRULLA;
    indicePunto = 0;
}

void Robot::Dibujar() {
    Enemigo::Dibujar();   // sprite + barra de vida
    if (EstaVivo() && estado == Estado::PERSIGUE) {
        Vector2 p = ObtenerPosicion();
        DrawText("!", (int)(p.x + ObtenerTamano() / 2 - 4), (int)(p.y - 32), 24, YELLOW);
    }
}