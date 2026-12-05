#pragma once
#include <vector>
#include "personaje.h"
#include "bfs.h"

// Tamano con el que se dibuja el enemigo (cabe en un pasillo de 64 px)
const float TAM_ENEMIGO = 56.0f;

// Enemigo zombie. Hereda de Personaje y redefine Mover: en vez de leer el teclado,
// camina siguiendo la ruta (lista de casillas) que le da el BFS.
class Enemigo : public Personaje {
    private:
        std::vector<Casilla> ruta;   // camino calculado por el BFS
        size_t indiceRuta;           // a cual casilla de la ruta va caminando
        Casilla ultimoObjetivo;      // casilla del jugador cuando se calculo la ruta
        bool tieneObjetivo;

        int vida;                    // vida actual
        int vidaMaxima;
        bool vivo;
        float tiempoInmune;          // despues de un golpe no recibe otro durante un rato

    public:
        // x, y = esquina superior izquierda de la CASILLA donde aparece (el constructor lo centra)
        Enemigo(float x, float y, float velocidad, int vida = 3);

        void CargarTexturas() override;      // imagenes del zombie
        void Mover(float dt) override;       // sigue la ruta, un eje a la vez
        void Dibujar() override;             // sprite (rojo si acaba de recibir un golpe) y barra de vida

        void RecibirDano(int cantidad);      // resta vida; si llega a 0, muere
        bool EstaVivo() const;
        int ObtenerVida() const;

        void AsignarRuta(const std::vector<Casilla>& nuevaRuta);
        bool TieneRuta() const;
        Casilla GetCasilla() const;          // casilla donde esta (segun el centro del sprite)
        bool EstaAlineado() const;           // true si esta justo en el centro de una casilla

        // Pide al BFS una ruta hacia 'objetivo' y se detiene en la casilla de AL LADO (no encima).
        // Solo recalcula cuando esta alineado en una casilla y el objetivo cambio,
        // para no dar vueltas raras.
        void Perseguir(const Mapa& mapa, Casilla objetivo);
};