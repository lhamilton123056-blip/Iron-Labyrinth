#pragma once
#include <raylib.h>
#include <string>
#include "nivel.h" 

// Una puerta bloqueada ocupa una casilla del mapa, mientras su cerradura siga bloqueada en ControlAcceso, actua como una pared;
// en cuanto se desbloquea, deja de estorbar para siempre
class Puerta {
private:
    Vector2 posicion;          // esquina superior izquierda de la casilla
    std::string idCerradura;   // a que llave le corresponde
    float radio = 72.0f;       // que tan cerca debe estar el jugador para intentar abrirla
                               // 72 para que se puea abrir desde arriba

public:
    Puerta(Vector2 posicion, const std::string& idCerradura)
        : posicion(posicion), idCerradura(idCerradura) {}

    Vector2 GetPosicion() const { return posicion; }
    const std::string& GetIdCerradura() const { return idCerradura; }

    // El rectangulo de colision: toda la casilla donde esta la puerta
    Rectangle ObtenerHitbox() const {
        return { posicion.x, posicion.y, (float)TAM_CASILLA, (float)TAM_CASILLA };
    }

    // true si el jugador esta lo bastante cerca para intentar abrirla con E
    bool EstaCerca(Vector2 centroJugador) const {
        Vector2 centroPuerta = { posicion.x + TAM_CASILLA / 2.0f, posicion.y + TAM_CASILLA / 2.0f };
        return CheckCollisionPointCircle(centroJugador, centroPuerta, radio);
    }
};