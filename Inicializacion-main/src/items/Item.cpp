#include "Item.h"

// Constructor por defecto
// id en -1 para que sea invalido, los demas valores son por defecto
Item::Item() {
    id = -1;
    nombre = "Sin nombre";
    posicion = {0, 0};
}

// Constructor con argumentos
Item::Item(int idRecibido, const std::string& nombreRecibido, Vector2 posicionRecibida) {
    id = idRecibido;
    nombre = nombreRecibido;
    posicion = posicionRecibida;
}

// Implementación del operador << donde se define qué se imprime
std::ostream& operator<<(std::ostream& os, const Item& item) {
    os << "Item[" << item.id << "] " << item.nombre << (item.recolectado ? " (recolectado)" : " (en el mapa)");
    return os;
}