#pragma once
#include "Item.h"

// Sirve para abrir la cerradura (puerta o cofre)
// Su propio id debe coincidir con idCerradura.
class Llave : public Item {
private:
    std::string idCerradura;   // Ejemplos: Puerta1..2..3..etc, Cofre1..2..3

public:
    Llave(int id, const std::string& nombre, Vector2 posicion, const std::string& idCerradura)
        : Item(id, nombre, posicion), idCerradura(idCerradura) {}

    const std::string& GetIdCerradura() const { return idCerradura; }

    // Al presionar la tecla de "usar", una llave sola no hace nada: solo avisa.
    // Solo se usa realmente cuando el jugador esta frente a la cerradura.
    void Usar(Jugador& jugador) override {
        std::cout << GetNombre() << ": busca la la cerradura que abre\n";
    }
};