#pragma once
#include <raylib.h>
#include <string>
#include <iostream>

// por el momento item solo sabe que Jugador existe
// se agregaran los atributos y metodos de jugador despues de hablarlo entre el equipo
class Jugador;

class Item {
protected:
    int id;
    std::string nombre;
    Vector2 posicion;
    bool recolectado = false;
    float radio = 12.0f;

public:
    Item();
    Item(int id, const std::string& nombre, Vector2 posicion);

    // Destructor virtual para liberar correctamente objetos hijos
    virtual ~Item() {}

    // Función virtual pura, para aplicar polimorfismo
    virtual void Usar(Jugador& jugador) = 0;

    int GetId() const { return id; }
    std::string GetNombre() const { return nombre; }
    Vector2 GetPosicion() const { return posicion; }
    bool EstaRecolectado() const { return recolectado; }
    void Recolectar() { recolectado = true; }
    float GetRadio() const { return radio; }

    // Permite imprimir un item con cout << item
    friend std::ostream& operator<<(std::ostream& os, const Item& item);
};