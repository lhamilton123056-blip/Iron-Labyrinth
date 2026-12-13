#pragma once
#include <fstream>
#include <iostream>
#include <string>
using std::ios;
using std::ifstream;
using std::ofstream;

class RegistroRecord {
private:
    int puntos;

public:
    RegistroRecord(int p = 0) { puntos = p; }
    int getPuntos() const { return puntos; }
};

class ArchivoRecord {
private:
    std::string nombreArchivo;

public:
    ArchivoRecord() { nombreArchivo = "record.dat"; }

    void guardar(int puntos) {
        ofstream archivo;
        archivo.open(nombreArchivo.c_str(), ios::out | ios::binary | ios::trunc);

        if (!archivo) {
            std::cout << "No se pudo abrir el archivo.\n";
            return;
        }

        RegistroRecord registro(puntos);
        archivo.write(reinterpret_cast<const char *>(&registro), sizeof(registro));
        archivo.close();
    }

    int leer() {
        ifstream archivo;
        archivo.open(nombreArchivo.c_str(), ios::in | ios::binary);

        if (!archivo) return 0;  

        RegistroRecord registro;
        if (!archivo.read(reinterpret_cast<char *>(&registro), sizeof(registro))) {
            registro = RegistroRecord();  
        }
        archivo.close();
        return registro.getPuntos();
    }
};