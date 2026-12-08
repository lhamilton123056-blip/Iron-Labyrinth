#pragma once
#include "Item.h"
// (No hace falta incluir player.h: Item.h ya declara "class Jugador;" y Usar() solo recibe una referencia)

// Los 3 materiales posibles de una espada
enum class MaterialEspada { MADERA, PIEDRA, HIERRO }; // Usamos una enumeracion pues solo puede ser de un tipo de material

class Espada : public Item {
private:
    MaterialEspada material;
    int danio;
    int durabilidadMax;
    int durabilidadActual;

public:
    Espada(int id, const std::string& nombre, Vector2 posicion, MaterialEspada material)
        : Item(id, nombre, posicion), material(material) {

        // Segun el material, se define el daño y la durabilidad maxima
        if (material == MaterialEspada::MADERA) {
            danio = 5;
            durabilidadMax = 10;
        } else if (material == MaterialEspada::PIEDRA) {
            danio = 10;
            durabilidadMax = 20;
        } else { // Aqui ya la unica opcion es que sea de hierro
            danio = 18;
            durabilidadMax = 35;
        }

        durabilidadActual = durabilidadMax; // empieza nueva, al 100%
    }

    MaterialEspada GetMaterial() const { return material; }   // para saber que icono dibujar
    int GetDanio() const { return danio; }
    int GetDurabilidadActual() const { return durabilidadActual; }
    int GetDurabilidadMax() const { return durabilidadMax; }

    bool EstaRota() const { return durabilidadActual <= 0; }

    // Se llama cada vez que el jugador golpea con esta espada.
    // Gasta 1 de durabilidad y regresa el daño a aplicar (0 si ya esta rota)
    int Golpear() {
        if (EstaRota()) {
            return 0;
        }
        durabilidadActual = durabilidadActual - 1;
        return danio;
    }

    // Al usarse, la espada se equipa (quedaria pendiente darle al Jugador
    // un lugar donde guardar el arma actual, por ahora solo lo avisamos en consola
    void Usar(Jugador& jugador) override {
        std::cout << GetNombre() << " equipada (" << danio << " de danio)\n";
    }
};