#pragma once
#include <raylib.h>
#include "Item.h"
#include "Inventory.h"
#include <vector>

class Cofre {
public:
    // La cuadricula tiene 3 filas y 6 columnas, 18 casillas en total
    static const int FILAS = 3;
    static const int COLUMNAS = 6;
    static const int TOTAL_SLOTS = FILAS * COLUMNAS;

    // Tamano del cofre al dibujarse (igual a una casilla del mapa)
    static constexpr float TAMANO = 64.0f;

private:
    Vector2 posicion; 
    float radio = 48.0f; // para saber que tan cerca debe estar el jugador para abrirlo
    bool interfazAbierta = false;
    std::string idCerradura;   // "" = cofre libre

    // Cada posicion de la lista es una casilla. nullptr = casilla vacia
    std::vector<Item*> slots;

    // Las 3 imagenes del cofre
    Texture2D texturaCerrado;
    Texture2D texturaAbierto;
    Texture2D texturaCuadricula;

public:
    Cofre(Vector2 posicion, const std::string& idCerradura) : posicion(posicion), idCerradura(idCerradura) {
        slots.resize(TOTAL_SLOTS, nullptr);
    }

    // No se puede copiar un cofre (evita borrar los mismos items dos veces)
    Cofre(const Cofre&) = delete;
    Cofre& operator=(const Cofre&) = delete;

    ~Cofre() {
        for (Item* item : slots) {
            if (item != nullptr) {
                delete item;
            }
        }
    }

    // Carga las 3 imagenes (llamar 1 sola vez, despues de InitWindow)
    void CargarTexturas() {
        texturaCerrado = LoadTexture("assets/Items/cofre.png");
        texturaAbierto = LoadTexture("assets/Items/cofre_abierto.png");
        texturaCuadricula = LoadTexture("assets/Items/cuadricula_cofre.png");
    }

    // Libera las 3 imagenes (llamar al cerrar el juego)
    void LiberarTexturas() {
        UnloadTexture(texturaCerrado);
        UnloadTexture(texturaAbierto);
        UnloadTexture(texturaCuadricula);
    }

    // Dibuja el cofre (cerrado o abierto, del tamano de una casilla)
    void Dibujar() {
        Texture2D textura = interfazAbierta ? texturaAbierto : texturaCerrado;
        Rectangle origen = { 0, 0, (float)textura.width, (float)textura.height };
        Rectangle destino = { posicion.x, posicion.y, TAMANO, TAMANO };
        DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
    }

    // Dibuja la cuadricula con los items, solo si interfazAbierta es true
    void DibujarInterfaz() {
        // Posicion de prueba, despues se ajusta
        int interfazX = 100;
        int interfazY = 100;

        DrawTexture(texturaCuadricula, interfazX, interfazY, WHITE);

        // Por el momento dibujamos un "?" en cada casilla ocupada
        // despues cuando haya imagenes por item lo remplazare
        for (int i = 0; i < TOTAL_SLOTS; i++) {
            if (slots[i] != nullptr) {
                int fila = i / COLUMNAS;
                int columna = i % COLUMNAS;
                int x = interfazX + 10 + columna * 44;
                int y = interfazY + 10 + fila * 44;
                DrawText("?", x + 12, y + 10, 20, WHITE);
            }
        }
    }

    // Pone un item en una casilla especifica para armar el cofre antes de jugar
    void ColocarItemEnSlot(int indiceSlot, Item* item) {
        if (indiceSlot >= 0 && indiceSlot < TOTAL_SLOTS) {
            delete slots[indiceSlot];   // por si ya habia algo ahi
            slots[indiceSlot] = item;
        }
    }

    Vector2 GetPosicion() const { return posicion; }
    float GetRadio() const { return radio; }
    bool InterfazEstaAbierta() const { return interfazAbierta; }

    // true si el jugador esta lo bastante cerca para poder abrir el cofre
    bool EstaCerca(Vector2 centroJugador) const {
        Vector2 centroCofre = { posicion.x + TAMANO / 2.0f, posicion.y + TAMANO / 2.0f };
        return CheckCollisionPointCircle(centroJugador, centroCofre, radio);
    }

    void AbrirInterfaz() { interfazAbierta = true; }
    void CerrarInterfaz() { interfazAbierta = false; }

    // Regresa el item de una casilla o nullptr si esta vacia
    Item* GetItemEnSlot(int indiceSlot) const {
        if (indiceSlot >= 0 && indiceSlot < TOTAL_SLOTS) {
            return slots[indiceSlot];
        }
        return nullptr;
    }

    bool EstaBloqueado() const { return !idCerradura.empty(); }
    const std::string& GetIdCerradura() const { return idCerradura; }

    // Si el jugador hizo click en una casilla que tiene un item, se va al inventario
    void RecolectarSlot(int indiceSlot, Inventory& inventarioJugador) {
        if (indiceSlot < 0 || indiceSlot >= TOTAL_SLOTS) return;

        Item* item = slots[indiceSlot];
        if (item != nullptr) {
            inventarioJugador += item;
            slots[indiceSlot] = nullptr;
        }
    }
};