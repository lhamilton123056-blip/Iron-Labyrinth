#pragma once
#include <string>
#include <raylib.h>
#include "src/items/Inventory.h"
#include "src/items/Espada.h"
#include "src/items/Pocion.h"
#include "src/items/Llave.h"

// Lo que lleva el jugador: su inventario y la espada que tiene equipada.
// (Vive aparte de Jugador para no tocar player.h; main.cpp tiene un Equipo y se lo pasa a quien lo necesite.)
class Equipo {
private:
    Inventory inventario;
    Espada* espada;            // la espada equipada. El dueno es el inventario; aqui solo se apunta a ella
    std::string aviso;         // mensaje corto en pantalla ("Recogiste: ...")
    float tiempoAviso;
    bool inventarioAbierto = false;
    int llavesRecogidas = 0;

public:
    Equipo() : espada(nullptr), tiempoAviso(0.0f) {}

    // El equipo tiene un inventario con punteros, igual que Inventory: no se copia
    Equipo(const Equipo&) = delete;
    Equipo& operator=(const Equipo&) = delete;

    Inventory& ObtenerInventario() { return inventario; }
    Espada* EspadaEquipada() const { return espada; }
    bool InventarioAbierto() const { return inventarioAbierto; }
    int ObtenerLlavesRecogidas() const { return llavesRecogidas; }

    // Lo mete al inventario y, si es una espada mejor que la equipada, la equipa
    void Guardar(Item* item) {
        inventario += item;
        Registrar(item);
    }

    // Para items que ya entraron al inventario por otro camino (por ejemplo, desde el cofre)
    void Registrar(Item* item) {
        Avisar("Recogiste: " + item->GetNombre());
        if (dynamic_cast<Llave*>(item) != nullptr) {
            llavesRecogidas++;
        }
        Espada* nueva = dynamic_cast<Espada*>(item);
        if (nueva == nullptr) { return; }
        bool esMejor = (espada == nullptr) || espada->EstaRota() || nueva->GetDanio() > espada->GetDanio();
        if (esMejor) {
            espada = nueva;
            Avisar(nueva->GetNombre() + " equipada");
        }
    }


    // Dano de UN golpe que si le llego al enemigo. Con espada: su dano, y gasta 1 de durabilidad.
    // Sin espada (o si esta rota): puno, 1 de dano.
    int Golpear() {
        if (espada != nullptr && !espada->EstaRota()) {
            int dano = espada->Golpear();
            if (espada->EstaRota()) Avisar(espada->GetNombre() + " se rompio");
            return dano;
        }
        return 1;
    }

    void Avisar(const std::string& texto) {
        aviso = texto;
        tiempoAviso = 2.5f;
    }

    void Actualizar(float dt) {
        if (IsKeyPressed(KEY_P)) inventarioAbierto = !inventarioAbierto;
        if (tiempoAviso > 0.0f) tiempoAviso -= dt;
    }

    // Pequeno panel en pantalla: arma equipada, su durabilidad y el ultimo aviso
    void DibujarHUD(int x, int y) const {
        if (espada != nullptr && !espada->EstaRota()) {
            DrawText(TextFormat("%s  %d/%d", espada->GetNombre().c_str(),
                                espada->GetDurabilidadActual(), espada->GetDurabilidadMax()), x, y, 20, WHITE);
        } else {
            DrawText("Sin espada: punos (1 de dano)", x, y, 20, LIGHTGRAY);
        }
        if (tiempoAviso > 0.0f) {
            DrawText(aviso.c_str(), x, y + 24, 20, YELLOW);
        }
        
    }

    bool UsarPocion(TipoPocion tipo, Jugador& jugador) {
        // Primero juntamos TODAS las pociones del tipo pedido (puede que tengas las 3 pociones de curacion a la vez)
        std::vector<Item*> candidatas = inventario.BuscarTodos([tipo](const Item* it) {
            const Pocion* p = dynamic_cast<const Pocion*>(it);
            return p != nullptr && p->GetTipo() == tipo;
        });

        // Si no encontro ninguna, avisamos y no hacemos nada mas
        if (candidatas.empty()) {
            Avisar("No tienes esa pocion");
            return false;
        }

        // De todas las candidatas, elegimos cual se va a usar.
        // Por defecto, la primera (sirve tal cual para la de resistencia, donde no hay "tamanos" que comparar)
        Item* elegida = candidatas[0];

        // Pero si es de curacion y hay varias, buscamos la que cure MENOS
        // (asi guardamos las grandes para cuando de verdad hagan falta, en vez de
        // gastar sin querer la de 100 en un golpe chiquito)
        if (tipo == TipoPocion::CURACION) {
            for (Item* it : candidatas) {
                const Pocion* p = dynamic_cast<const Pocion*>(it);        // la que estamos revisando
                const Pocion* mejor = dynamic_cast<const Pocion*>(elegida); // la mejor encontrada hasta ahora
                if (p->GetCantidadCuracion() < mejor->GetCantidadCuracion()) {
                    elegida = it;   // encontramos una mas chica, se vuelve la nueva candidata
                }
            }
        }

        // Ya decidido cual, se aplica su efecto, se saca del inventario y se destruye (se consume)
        elegida->Usar(jugador);
        inventario.Extraer(elegida);
        delete elegida;
        return true;
    }
};