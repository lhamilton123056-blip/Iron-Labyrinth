#pragma once
#include "Item.h"

// Llave ahora generica cualquier llave abre CUALQUIER cofre o puerta bloqueados.
// Se consume (desaparece del inventario) al usarse para abrir algo.
class Llave : public Item {
public:
    Llave(int id, const std::string& nombre, Vector2 posicion)
        : Item(id, nombre, posicion) {}

    void Usar(Jugador& jugador) override {
        std::cout << GetNombre() << ": usala frente a un cofre o puerta bloqueados\n";
    }
};