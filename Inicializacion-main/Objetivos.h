#pragma once
#include <raylib.h>

// Los 3 objetivos del juego: juntar llaves, derrotar enemigos y terminar el juego
class Objetivos {
private:
    int llaves = 1;
    int derrotados = 10;

public:
    static constexpr int META_LLAVES = 3;
    static constexpr int META_ENEMIGOS = 10;

    void Actualizar(int llavesRecogidas, int enemigosDerrotados) {
        llaves = llavesRecogidas;
        derrotados = enemigosDerrotados;
    }

    // La salida se desbloquea al cumplir los dos primeros objetivos
    bool SalidaAbierta() const { return llaves >= META_LLAVES && derrotados >= META_ENEMIGOS; }

    // Contador en pantalla (coordenadas de pantalla)
    void Dibujar(int x, int y) const {
        DrawText(TextFormat("Llaves: %d/%d", llaves < META_LLAVES ? llaves : META_LLAVES, META_LLAVES),
                 x, y, 20, llaves >= META_LLAVES ? GREEN : WHITE);
        DrawText(TextFormat("Enemigos: %d/%d", derrotados < META_ENEMIGOS ? derrotados : META_ENEMIGOS, META_ENEMIGOS),
                 x, y + 24, 20, derrotados >= META_ENEMIGOS ? GREEN : WHITE);
        DrawText(SalidaAbierta() ? "Salida: ABIERTA" : "Salida: bloqueada",
                 x, y + 48, 20, SalidaAbierta() ? GREEN : LIGHTGRAY);
    }
};