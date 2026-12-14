#pragma once
#include <vector>
#include "enemigo.h"

// Robot: otro tipo de enemigo. Hereda de Enemigo y solo cambia COMO piensa:
// patrulla una lista de puntos; si el jugador queda a pocos pasos, lo persigue;
// si lo pierde de vista, vuelve a patrullar. (Es una maquina de estados finita.)
class Robot : public Enemigo {
    public:
        enum class Estado { PATRULLA, PERSIGUE };

    private:
        Estado estado;
        std::vector<Casilla> puntos;   // casillas por las que patrulla, en orden (la primera es donde aparece)
        size_t indicePunto;            // a cual punto va
        int radioVision;               // cuantos pasos de camino puede "ver" al jugador

    public:
        // x, y = casilla donde aparece; puntosPatrulla = los demas puntos del recorrido
        Robot(float x, float y, float velocidad, int vida,
              const std::vector<Casilla>& puntosPatrulla, int radioVision = 4);

        void Pensar(const Mapa& mapa, Casilla casillaJugador) override;   // patrulla / persigue
        const char* PrefijoSprites() const override;                      // imagenes del robot
        void Dibujar() override;                                          // agrega un "!" cuando persigue
        void Reiniciar() override;                                        // vuelve a patrullar desde el inicio
        Estado ObtenerEstado() const;
};