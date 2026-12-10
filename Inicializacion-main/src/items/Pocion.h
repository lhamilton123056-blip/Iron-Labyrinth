#pragma once
#include "Item.h"

enum class TipoPocion { CURACION, RESISTENCIA }; // Una enumeracion para los dos tipos e pociones

// Una sola clase para las dos pociones (curacion y resistencia)
// Las 3 pociones de curacion (100/50/25) son 3 instancias de esta misma clase
class Pocion : public Item {
private:
    TipoPocion tipo;
    int cantidadCuracion;        // vida que restaura (25, 50 o 100) o 0 si euna pocion de curacion
    float duracionResistencia;   // duracion del efecto (0 si es de curacion)
    float porcentajeDano;        // que fraccion del daño que se recibe mientras dura (0.5 = la mitad)

    // Constructor privado: asi no se puede crear por accidente una pocion de curacion con duracion de resistencia
    Pocion(int id, const std::string& nombre, Vector2 posicion, TipoPocion tipo, int cantidadCuracion, float duracionResistencia, float porcentajeDano)
        : Item(id, nombre, posicion), tipo(tipo), // llama al constructor de la clase padre Item
          cantidadCuracion(cantidadCuracion), // estos de abajo toman el parametro y lo guardan en el atributo
          duracionResistencia(duracionResistencia),
          porcentajeDano(porcentajeDano) {}

public:
    static Pocion* CrearCuracion(int id, const std::string& nombre, Vector2 posicion, int cantidad) {
        return new Pocion(id, nombre, posicion, TipoPocion::CURACION, cantidad, 0.0f, 1.0f);
    }

    // porcentajeDanoRecibido = 0.5 -> mientras dura, el jugador solo recibe la mitad del dano
    static Pocion* CrearResistencia(int id, const std::string& nombre, Vector2 posicion,
                                     float duracionSegundos, float porcentajeDanoRecibido = 0.5f) {
        return new Pocion(id, nombre, posicion, TipoPocion::RESISTENCIA, 0, duracionSegundos, porcentajeDanoRecibido);
    }

    TipoPocion GetTipo() const { return tipo; }
    int GetCantidadCuracion() const { return cantidadCuracion; }
    float GetDuracionResistencia() const { return duracionResistencia; }
    float GetPorcentajeDano() const { return porcentajeDano; }

    void Usar(Jugador& jugador) override;
};