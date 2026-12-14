#pragma once
#include <vector>
#include <raylib.h>
#include "nivel.h"
#include "enemigo.h"
#include "bfs.h"
#include "conversion.h"

// Un monticulo: de el salen zombies mientras el jugador este cerca.
// Cada monticulo tiene un grupo fijo de zombies (maxVivos). Al principio estan "apagados" y van
// saliendo uno por uno. Cuando uno muere, el monticulo lo reutiliza y sale otra vez, hasta llegar
// a 'totalMaximo' en total; despues el monticulo se agota y ya no genera mas.
class Monticulo {
private:
    Vector2 posicion;             // esquina superior izquierda de su casilla, en pixeles
    std::vector<Enemigo*> hijos;  // sus zombies (los posee main.cpp; aqui solo se apunta a ellos)
    int maxVivos;                 // cuantos pueden estar vivos a la vez
    int totalMaximo;              // cuantos puede generar en total
    int generados;                // cuantos ha generado hasta ahora
    float intervalo;              // segundos entre un zombie y el siguiente
    float tiempo;                 // cuenta hacia el siguiente zombie
    int radioPasos;               // el jugador debe estar a esta cantidad de pasos de camino, o menos
    bool activo;                  // true si el jugador esta cerca (segun el BFS)
    float tiempoRevision;         // cada cuanto se vuelve a preguntar al BFS si el jugador esta cerca
    float efecto;                 // tiempo que le queda al polvo que sale cuando aparece un zombie

public:
    Monticulo(Vector2 posicion, int maxVivos = 2, int totalMaximo = 6, float intervalo = 5.0f, int radioPasos = 12)
        : posicion(posicion), maxVivos(maxVivos), totalMaximo(totalMaximo), generados(0),
          intervalo(intervalo), tiempo(intervalo - 1.0f), radioPasos(radioPasos),
          activo(false), tiempoRevision(0.0f), efecto(0.0f) {}

    Casilla GetCasilla() const { return PixelACasilla(posicion.x + 1.0f, posicion.y + 1.0f); }
    Vector2 ObtenerPosicion() const { return posicion; }
    int Generados() const { return generados; }
    bool Agotado() const { return generados >= totalMaximo; }
    bool EstaActivo() const { return activo; }

    // Le asigna un zombie. Queda apagado hasta que al monticulo le toque sacarlo.
    void Registrar(Enemigo* enemigo) {
        enemigo->Desactivar();
        hijos.push_back(enemigo);
    }

    int Vivos() const {
        int n = 0;
        for (const Enemigo* e : hijos) if (e->EstaVivo()) n++;
        return n;
    }

    // Una vez por cuadro. 'mapa' es el de 0 y 1 que usa el BFS.
    void Actualizar(float dt, const Mapa& mapa, Casilla casillaJugador) {
        if (efecto > 0.0f) efecto -= dt;

        // Cada medio segundo pregunta al BFS cuantos pasos de camino hay hasta el jugador
        tiempoRevision -= dt;
        if (tiempoRevision <= 0.0f) {
            tiempoRevision = 0.5f;
            std::vector<Casilla> camino = BuscarRutaBFS(mapa, GetCasilla(), casillaJugador);
            activo = !camino.empty() && (int)camino.size() - 1 <= radioPasos;
        }
        if (!activo || Agotado()) return;

        tiempo += dt;
        if (tiempo < intervalo) return;
        if (Vivos() >= maxVivos) return;   // ya hay los que puede haber: espera a que mueran

        for (Enemigo* e : hijos) {
            if (!e->EstaVivo()) {          // un zombie apagado o muerto: sale de nuevo
                e->Reiniciar();
                generados++;
                tiempo = 0.0f;
                efecto = 0.6f;
                break;
            }
        }
    }

    // Para "reiniciar partida": apaga a sus zombies y vuelve a empezar
    void Reiniciar() {
        for (Enemigo* e : hijos) e->Desactivar();
        generados = 0;
        tiempo = intervalo - 1.0f;
        activo = false;
        tiempoRevision = 0.0f;
        efecto = 0.0f;
    }

    void Dibujar(Texture2D textura) const {
        Rectangle origen = { 0, 0, (float)textura.width, (float)textura.height };
        Rectangle destino = { posicion.x, posicion.y, (float)TAM_CASILLA, (float)TAM_CASILLA };
        Color tinte = Agotado() ? Color{120, 120, 120, 255} : WHITE;   // agotado: se ve apagado
        DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, tinte);

        if (efecto > 0.0f) {   // polvo que sale al aparecer un zombie
            float t = 1.0f - efecto / 0.6f;
            int cx = (int)(posicion.x + TAM_CASILLA / 2.0f);
            int cy = (int)(posicion.y + TAM_CASILLA / 2.0f);
            DrawCircleLines(cx, cy, 8.0f + 30.0f * t, Fade(Color{210, 180, 130, 255}, 1.0f - t));
            DrawCircleLines(cx, cy, 4.0f + 20.0f * t, Fade(Color{210, 180, 130, 255}, 1.0f - t));
        }
    }
};

// Todos los montículos del nivel
class Monticulos {
private:
    std::vector<Monticulo*> lista;
    Texture2D textura;

public:
    Monticulos() : textura(Texture2D{}) {}

    // Guarda punteros que el destructor borra: no se copia
    Monticulos(const Monticulos&) = delete;
    Monticulos& operator=(const Monticulos&) = delete;
    ~Monticulos() { for (Monticulo* m : lista) delete m; }

    // Casillas (fila, columna) para probar mientras el mapa no tenga ninguna M. Se descartan solas
    // si caen en una pared o en un lugar al que el jugador no puede llegar.
    static std::vector<Casilla> CasillasDePrueba() {
        return { {68, 52}, {12, 52}, {12, 92} };
    }

    int Cantidad() const { return (int)lista.size(); }
    Monticulo* Obtener(int i) const { return lista[i]; }

    // Crea un monticulo en cada M del mapa (o en las casillas de prueba si no hay ninguna).
    // Sus zombies se agregan a 'enemigos' (la lista de main.cpp), asi se mueven, atacan y se dibujan
    // igual que los demas. Llamar ANTES de cargar las texturas de los enemigos.
    void Crear(const Nivel& nivel, const Mapa& mapa, std::vector<Enemigo*>& enemigos,
               int maxVivos = 2, int totalMaximo = 6, float velocidadZombie = 90.0f, int vidaZombie = 12) {
        std::vector<Vector2> posiciones = nivel.PuntosMonticulo();

        if (posiciones.empty()) {
            Vector2 ini = nivel.InicioJugador();
            Casilla casillaInicio = PixelACasilla(ini.x + 1.0f, ini.y + 1.0f);
            for (Casilla c : CasillasDePrueba()) {
                bool dentro = c.fila >= 0 && c.fila < (int)mapa.size() && c.col >= 0 && c.col < (int)mapa[c.fila].size();
                if (!dentro || mapa[c.fila][c.col] != 0) continue;                       // pared
                if (BuscarRutaBFS(mapa, casillaInicio, c).empty()) continue;             // inalcanzable
                posiciones.push_back({ (float)(c.col * TAM_CASILLA), (float)(c.fila * TAM_CASILLA) });
            }
        }

        for (Vector2 p : posiciones) {
            Monticulo* m = new Monticulo(p, maxVivos, totalMaximo);
            for (int i = 0; i < maxVivos; i++) {
                Enemigo* zombie = new Enemigo(p.x, p.y, velocidadZombie, vidaZombie);
                enemigos.push_back(zombie);   // main.cpp es el dueno: los carga, actualiza, dibuja y borra
                m->Registrar(zombie);
            }
            lista.push_back(m);
        }
    }

    void CargarTexturas() { textura = LoadTexture("assets/Mapa/monticulo.png"); }
    void LiberarTexturas() { UnloadTexture(textura); }

    void Actualizar(float dt, const Mapa& mapa, Vector2 centroJugador) {
        Casilla cj = PixelACasilla(centroJugador.x, centroJugador.y);
        for (Monticulo* m : lista) m->Actualizar(dt, mapa, cj);
    }

    void Reiniciar() { for (Monticulo* m : lista) m->Reiniciar(); }

    void Dibujar() const { for (const Monticulo* m : lista) m->Dibujar(textura); }
};
