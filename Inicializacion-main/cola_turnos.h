#pragma once

#include <functional>
#include <queue>
#include <vector>
#include <cstdlib>

#include <raylib.h>
#include "enemigo.h"
#include "conversion.h"

// Un enemigo con su prioridad de actuacion.
// Un valor menor significa que debe actualizarse antes.
struct TurnoEnemigo {
    Enemigo* enemigo = nullptr;
    float prioridad = 0.0f;
    std::size_t ordenInsercion = 0;

    // std::greater usa operator>; asi priority_queue funciona como min-heap.
    bool operator>(const TurnoEnemigo& otro) const {
        if (prioridad != otro.prioridad) {
            return prioridad > otro.prioridad;
        }
        return ordenInsercion > otro.ordenInsercion;
    }
};

class ColaTurnosEnemigos {
private:
    using HeapTurnos = std::priority_queue<
        TurnoEnemigo,
        std::vector<TurnoEnemigo>,
        std::greater<TurnoEnemigo>
    >;

    HeapTurnos heap;

    static float CalcularPrioridad(const Enemigo* enemigo, Vector2 centroJugador) {
        const Rectangle hitbox = enemigo->ObtenerHitbox();

        const float centroX = hitbox.x + hitbox.width * 0.5f;
        const float centroY = hitbox.y + hitbox.height * 0.5f;

        const Casilla posicionEnemigo = PixelACasilla(centroX, centroY);
        const Casilla posicionJugador = PixelACasilla(centroJugador.x, centroJugador.y);

        // Distancia Manhattan: menos casillas de separacion = mayor prioridad.
        const int distancia =
            std::abs(posicionEnemigo.fila - posicionJugador.fila) +
            std::abs(posicionEnemigo.col - posicionJugador.col);

        return static_cast<float>(distancia);
    }

public:
    void Limpiar() {
        while (!heap.empty()) {
            heap.pop();
        }
    }

    void CargarEnemigosVivos(const std::vector<Enemigo*>& enemigos, Vector2 centroJugador) {
        Limpiar();

        std::size_t orden = 0;
        for (Enemigo* enemigo : enemigos) {
            if (enemigo == nullptr || !enemigo->EstaVivo()) {
                continue;
            }

            heap.push(TurnoEnemigo{
                enemigo,
                CalcularPrioridad(enemigo, centroJugador),
                orden++
            });
        }
    }

    bool Vacia() const {
        return heap.empty();
    }

    Enemigo* Siguiente() {
        if (heap.empty()) {
            return nullptr;
        }

        Enemigo* siguiente = heap.top().enemigo;
        heap.pop();
        return siguiente;
    }
};
