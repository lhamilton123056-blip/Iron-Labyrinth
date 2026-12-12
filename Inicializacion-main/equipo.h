#pragma once
#include <string>
#include <raylib.h>
#include "src/items/Inventory.h"
#include "src/items/Espada.h"

// Lo que lleva el jugador: su inventario y la espada que tiene equipada.
// (Vive aparte de Jugador para no tocar player.h; main.cpp tiene un Equipo y se lo pasa a quien lo necesite.)
class Equipo {
private:
    Inventory inventario;
    Espada* espada;            // la espada equipada. El dueno es el inventario; aqui solo se apunta a ella
    std::string aviso;         // mensaje corto en pantalla ("Recogiste: ...")
    float tiempoAviso;
    bool inventarioAbierto = false;


public:
    Equipo() : espada(nullptr), tiempoAviso(0.0f) {}

    // El equipo tiene un inventario con punteros, igual que Inventory: no se copia
    Equipo(const Equipo&) = delete;
    Equipo& operator=(const Equipo&) = delete;

    Inventory& ObtenerInventario() { return inventario; }
    Espada* EspadaEquipada() const { return espada; }
    bool InventarioAbierto() const { return inventarioAbierto; }

    // Lo mete al inventario y, si es una espada mejor que la equipada, la equipa
    void Guardar(Item* item) {
        inventario += item;
        Registrar(item);
    }

    // Para items que ya entraron al inventario por otro camino (por ejemplo, desde el cofre)
    void Registrar(Item* item) {
        Avisar("Recogiste: " + item->GetNombre());
        Espada* nueva = dynamic_cast<Espada*>(item);   // solo las espadas se equipan
        if (nueva == nullptr) return;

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
};
