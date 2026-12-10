#include "Pocion.h"
#include "../../player.h"
#include <iostream>

// Pendiente agregar Curar y ActivarResistencia en personaje.h

void Pocion::Usar(Jugador& jugador) {
    if (tipo == TipoPocion::CURACION) {
        jugador.Curar(cantidadCuracion);
        std::cout << GetNombre() << ": +" << cantidadCuracion << " de vida\n";
    } else {
        jugador.ActivarResistencia(duracionResistencia, porcentajeDano);
        std::cout << GetNombre() << ": resistencia activa " << duracionResistencia << "s\n";
    }
}