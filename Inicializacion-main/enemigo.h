#pragma once
#include <vector>
#include "personaje.h"
#include "bfs.h"

// Tamano con el que se dibuja el enemigo (cabe en un pasillo de 64 px)
const float TAM_ENEMIGO = 56.0f;

// Enemigo base (por defecto, el zombie). Hereda de Personaje y redefine Mover: en vez de leer
// el teclado, camina siguiendo la ruta (lista de casillas) que le da el BFS.
// Los otros tipos de enemigo (Robot) heredan de esta clase y cambian dos cosas:
//   - Pensar(): COMO deciden a donde ir (el zombie persigue, el robot patrulla)
//   - PrefijoSprites(): que imagenes usan
class Enemigo : public Personaje {
    private:
        std::vector<Casilla> ruta;   // camino calculado por el BFS
        size_t indiceRuta;           // a cual casilla de la ruta va caminando
        Casilla ultimoObjetivo;      // casilla del jugador cuando se calculo la ruta
        bool tieneObjetivo;

        int danoAtaque;              // cuanta vida le quita al objetivo en cada golpe
        float esperaAtaque;          // segundos entre un golpe y el siguiente
        float tiempoParaAtacar;      // cuenta regresiva: cuando llega a 0 puede golpear

        // animacion de golpe (3 cuadros, igual que la del jugador)
        Texture2D ataque[3];
        bool atacando;               // true mientras dura el golpe (el zombie se queda quieto)
        float tiempoAtaque;          // cuanto lleva dando el golpe
        float duracionAtaque;        // cuanto dura el golpe completo
        int frameAtaque;
        bool ataqueIzquierda;        // true si el golpe va hacia la izquierda

    protected:
        // Para los hijos: ir hasta una casilla exacta (ruta completa del BFS)
        void IrA(const Mapa& mapa, Casilla destino);
        // Para los hijos: olvida a quien perseguia, asi la proxima vez recalcula la ruta
        void OlvidarObjetivo();

    public:
        // x, y = esquina superior izquierda de la CASILLA donde aparece (el constructor lo centra)
        Enemigo(float x, float y, float velocidad, int vida = 3);

        void CargarTexturas() override;      // imagenes (segun PrefijoSprites)
        void Mover(float dt) override;       // sigue la ruta, un eje a la vez
        void ActualizarAnimacion(float dt) override;   // caminar, o el golpe si esta atacando
        void LiberarRecursos() override;     // libera tambien las imagenes del golpe
        void Dibujar() override;             // dibuja como Personaje y le agrega la barra de vida
        void RecibirDano(int cantidad) override;   // la vida es de Personaje; aqui ademas deja de seguir su ruta
        void Reiniciar() override;           // vuelve a su casilla inicial con la vida llena y sin ruta

        // ---- polimorfismo: cada tipo de enemigo redefine estas dos ----
        virtual void Pensar(const Mapa& mapa, Casilla casillaJugador);   // zombie: persigue
        virtual const char* PrefijoSprites() const;   // carpeta + nombre comun de sus imagenes

        // Si el objetivo (el jugador o cualquier Personaje) esta pegado al zombie y ya paso la
        // espera, le quita vida. Llamarla una vez por cuadro.
        void Atacar(Personaje& objetivo, float dt);
        bool EstaAtacando() const;

        void AsignarRuta(const std::vector<Casilla>& nuevaRuta);
        bool TieneRuta() const;
        Casilla GetCasilla() const;          // casilla donde esta (segun el centro del sprite)
        bool EstaAlineado() const;           // true si esta justo en el centro de una casilla

        // Pide al BFS una ruta hacia 'objetivo' y se detiene en la casilla de AL LADO (no encima).
        // Solo recalcula cuando esta alineado en una casilla y el objetivo cambio,
        // para no dar vueltas raras.
        void Perseguir(const Mapa& mapa, Casilla objetivo);
};