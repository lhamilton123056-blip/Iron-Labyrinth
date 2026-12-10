#pragma once
#include <unordered_map>
#include <string>
#include "Inventory.h"
#include "Llave.h"

// Registro de que puertas/cofres del nivel estan bloqueados.
// Es una tabla hash: idCerradura (sigue bloqueada?). Consultar o desbloquear
class ControlAcceso {
private:
    std::unordered_map<std::string, bool> bloqueada;   // true significa que sigue bloqueada

public:
    // Llamarla al cargar el nivel, una vez por cada puerta/cofre bloqueado
    void RegistrarCerradura(const std::string& idCerradura, bool bloqueadaAlInicio = true) {
        bloqueada[idCerradura] = bloqueadaAlInicio;
    }

    bool EstaBloqueada(const std::string& idCerradura) const {
        auto it = bloqueada.find(idCerradura);
        return it != bloqueada.end() && it->second;   // si no esta registrada, se asume abierta
    }

    // El jugador intenta abrir una cerradura: si ya esta abierta, true de una vez.
    // Si no, busca en su inventario una llave que coincida y, si la tiene, desbloquea.
    bool Desbloquear(const std::string& idCerradura, Inventory& inventario) {
        if (!EstaBloqueada(idCerradura)) return true;

        Llave* llave = inventario.BuscarLlave(idCerradura);
        if (llave == nullptr) return false;   // no trae la llave correcta

        bloqueada[idCerradura] = false;
        return true;
    }
};