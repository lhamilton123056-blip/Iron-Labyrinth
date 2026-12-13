#pragma once
#include "Item.h"
#include <vector>
#include <ostream>
#include "Llave.h"
#include <functional>

class Inventory {
private:
    std::vector<Item*> items;

public:
    Inventory() {}

    // Prohibimos copiar el inventario: guarda punteros y su destructor los borra,
    // si se copiara, cada item se borraria dos veces y el juego se cerraria con error
    Inventory(const Inventory&) = delete;
    Inventory& operator=(const Inventory&) = delete;

    // Destructor para liberar la memoria de cada item que el inventario tenga
    ~Inventory() {
        for (Item* item : items) {
            delete item;
        }
    }

    // Para poder escribir inventario += Llave en vez de inventario.Agregar(Llave)
    Inventory& operator+=(Item* nuevoItem) {
        // Agregamos el nuevo item al final de la lista
        items.push_back(nuevoItem);

        // Regresamos el inventario actual
        // Esto nos permite hacer inventario += item;
        Inventory& esteInventario = *this;
        return esteInventario;
    }

    // Busca si hay un item en especifico en el inventario
    bool TieneItem(const std::string& nombre) const {
        for (Item* item : items) { // for que aprendimos en clase
            if (item->GetNombre() == nombre) return true;
        }
        return false;
    }

    int CantidadItems() const {
        return (int)items.size();
    }
    const std::vector<Item*>& ObtenerItems() const { return items; }

    // Sobrecarga del operador << 
    // permite hacer std::cout << miInventario para ver todo el contenido de una
    friend std::ostream& operator<<(std::ostream& os, const Inventory& inv) {
        os << "Inventario (" << inv.items.size() << " items):\n";
        for (Item* item : inv.items) {
            os << "  - " << *item << "\n"; // reutiliza el operador<< que ya hicimos en Item
        }
        return os;
    }

    Item* Buscar(const std::function<bool(const Item*)>& condicion) const {
        for (Item* item : items) {
            if (condicion(item)) return item;
        }
        return nullptr;
    }

    // Como Buscar() solo regresa la primera coincidencia, esta variante junta todas
    // las que cumplan la condicion. Sirve para cuando hay que comparar entre varias
    // Principalmente para saber cual es la pocion mas chica y usar esa
    std::vector<Item*> BuscarTodos(const std::function<bool(const Item*)>& condicion) const {
        std::vector<Item*> resultado;
        for (Item* item : items) {
            if (condicion(item)) resultado.push_back(item);
        }
        return resultado;
    }

    void Extraer(Item* item) {
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i] == item) { items.erase(items.begin() + i); return; }
        }
    }

    Llave* BuscarLlave(const std::string& idCerradura) const {
        for (Item* item : items) {
            Llave* l = dynamic_cast<Llave*>(item);
            if (l != nullptr && l->GetIdCerradura() == idCerradura) return l;
        }
        return nullptr;
    }
};