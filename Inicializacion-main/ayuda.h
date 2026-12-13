#pragma once
#include <fstream>
#include <string>

class ArchivoAyuda {
public:
    std::string leer() {
        using namespace std; 

        ifstream archivo;
        archivo.open("assets/ayuda.txt", ios::in);   

        if (!archivo) {
            return "No se pudo abrir el archivo.";
        }

        string texto;
        string linea;
        while (getline(archivo, linea)) {   // un renglon a la vez
            texto += linea + "\n";
        }
        archivo.close();
        return texto;
    }
};