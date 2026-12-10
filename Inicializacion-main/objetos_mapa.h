#pragma once
#include <vector>
#include <raylib.h>
#include "nivel.h"
#include "player.h"
#include "equipo.h"
#include "src/items/Cofre.h"
#include "src/items/Espada.h"

// Los objetos que hay en el mapa: espadas en el piso (las O del dibujo del nivel) y cofres (las C).
// Se encarga de crearlos, dibujarlos y de la interaccion con el jugador:
//   E cerca de un objeto -> lo recoge.   E cerca de un cofre -> lo abre / cierra.
//   Clic en una casilla del cofre abierto -> pasa ese item al inventario.
class ObjetosMapa {
private:
    // Posicion de la cuadricula del cofre en pantalla: igual a la de Cofre::DibujarInterfaz
    static constexpr int INTERFAZ_X = 100;
    static constexpr int INTERFAZ_Y = 100;

    std::vector<Item*> sueltos;    // objetos en el piso (este objeto es el dueno hasta que se recogen)
    std::vector<Cofre*> cofres;
    Texture2D iconos[3];           // espada de madera, de piedra y de hierro
    Vector2 ultimoCentro;          // centro del jugador en el ultimo cuadro (para los letreros)

    // indice 0 = madera, 1 = piedra, 2 = hierro
    static Espada* CrearEspada(int indice, Vector2 posicion) {
        static const MaterialEspada materiales[3] = { MaterialEspada::MADERA, MaterialEspada::PIEDRA, MaterialEspada::HIERRO };
        static const char* nombres[3] = { "Espada de madera", "Espada de piedra", "Espada de hierro" };
        return new Espada(indice + 1, nombres[indice], posicion, materiales[indice]);
    }

    static Rectangle RectanguloDeSlot(int i) {
        return { (float)(INTERFAZ_X + 10 + (i % Cofre::COLUMNAS) * 44),
                 (float)(INTERFAZ_Y + 10 + (i / Cofre::COLUMNAS) * 44), 40.0f, 40.0f };
    }

    // Dibuja el icono de un item dentro de un rectangulo. Hoy solo hay espadas.
    void DibujarIcono(const Item& item, Rectangle destino) const {
        const Espada* e = dynamic_cast<const Espada*>(&item);
        if (e == nullptr) return;
        int indice = (e->GetMaterial() == MaterialEspada::MADERA) ? 0 : (e->GetMaterial() == MaterialEspada::PIEDRA) ? 1 : 2;
        Rectangle origen = { 0, 0, (float)iconos[indice].width, (float)iconos[indice].height };
        DrawTexturePro(iconos[indice], origen, destino, {0, 0}, 0.0f, WHITE);
    }

    static Vector2 CentroDeCasilla(Vector2 esquina) {
        return { esquina.x + TAM_CASILLA / 2.0f, esquina.y + TAM_CASILLA / 2.0f };
    }

public:
    ObjetosMapa() : ultimoCentro({0, 0}) {
        for (int i = 0; i < 3; i++) iconos[i] = Texture2D{};
    }

    // Guarda punteros que el destructor borra: no se copia
    ObjetosMapa(const ObjetosMapa&) = delete;
    ObjetosMapa& operator=(const ObjetosMapa&) = delete;

    ~ObjetosMapa() {
        for (Item* i : sueltos) delete i;
        for (Cofre* c : cofres) delete c;   // el cofre borra los items que le queden
    }

    // O -> espadas en el piso (madera, piedra, hierro, y vuelve a empezar).
    // C -> un cofre con las tres espadas adentro.
    void Crear(const Nivel& nivel) {
        std::vector<Vector2> posiciones = nivel.Objetos();
        for (size_t i = 0; i < posiciones.size(); i++) {
            sueltos.push_back(CrearEspada((int)(i % 3), posiciones[i]));
        }
        for (Vector2 p : nivel.Cofres()) {
            Cofre* cofre = new Cofre(p);
            for (int k = 0; k < 3; k++) cofre->ColocarItemEnSlot(k, CrearEspada(k, {0, 0}));
            cofres.push_back(cofre);
        }
    }

    // Llamar despues de InitWindow
    void CargarTexturas() {
        iconos[0] = LoadTexture("assets/Items/espada_madera.png");
        iconos[1] = LoadTexture("assets/Items/espada_piedra.png");
        iconos[2] = LoadTexture("assets/Items/espada_hierro.png");
        for (Cofre* c : cofres) c->CargarTexturas();
    }

    void LiberarTexturas() {
        for (int i = 0; i < 3; i++) UnloadTexture(iconos[i]);
        for (Cofre* c : cofres) c->LiberarTexturas();
    }

    int CantidadSueltos() const { return (int)sueltos.size(); }
    int CantidadCofres() const { return (int)cofres.size(); }
    Cofre* ObtenerCofre(int i) const { return cofres[i]; }

    // Una vez por cuadro: tecla E y clics del mouse
    void Actualizar(const Jugador& jugador, Equipo& equipo) {
        ultimoCentro = jugador.ObtenerCentro();

        // Si el jugador se aleja de un cofre abierto, se cierra solo
        for (Cofre* c : cofres) {
            if (c->InterfazEstaAbierta() && !c->EstaCerca(ultimoCentro)) c->CerrarInterfaz();
        }

        if (jugador.QuiereRecoger()) {   // se presiono E
            Cofre* cercano = nullptr;
            for (Cofre* c : cofres) {
                if (c->EstaCerca(ultimoCentro)) cercano = c;
            }

            if (cercano != nullptr) {
                // E junto a un cofre: lo abre o lo cierra
                if (cercano->InterfazEstaAbierta()) cercano->CerrarInterfaz();
                else cercano->AbrirInterfaz();
            } else {
                // E junto a un objeto del piso: lo recoge
                Rectangle zona = jugador.ObtenerZonaInteraccion();
                for (size_t i = 0; i < sueltos.size(); i++) {
                    if (CheckCollisionPointRec(CentroDeCasilla(sueltos[i]->GetPosicion()), zona)) {
                        Item* item = sueltos[i];
                        item->Recolectar();
                        sueltos.erase(sueltos.begin() + i);   // ya no es del mapa: ahora es del inventario
                        equipo.Guardar(item);
                        break;
                    }
                }
            }
        }

        // Clic en una casilla de un cofre abierto: el item pasa al inventario
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            for (Cofre* c : cofres) {
                if (!c->InterfazEstaAbierta()) continue;
                for (int i = 0; i < Cofre::TOTAL_SLOTS; i++) {
                    Item* item = c->GetItemEnSlot(i);
                    if (item != nullptr && CheckCollisionPointRec(mouse, RectanguloDeSlot(i))) {
                        c->RecolectarSlot(i, equipo.ObtenerInventario());   // lo pasa al inventario
                        item->Recolectar();
                        equipo.Registrar(item);                              // y lo equipa si es mejor
                        break;
                    }
                }
            }
        }
    }

    // Objetos del piso, cofres y letreros (dibujar antes que a los personajes)
    void Dibujar() {
        for (Item* item : sueltos) {
            Vector2 p = item->GetPosicion();
            DibujarIcono(*item, { p.x + 12, p.y + 12, 40, 40 });
            if (CheckCollisionPointCircle(ultimoCentro, CentroDeCasilla(p), 50.0f)) {
                DrawText("E: recoger", (int)p.x - 4, (int)p.y - 16, 18, WHITE);
            }
        }
        for (Cofre* c : cofres) {
            c->Dibujar();
            if (!c->InterfazEstaAbierta() && c->EstaCerca(ultimoCentro)) {
                Vector2 p = c->GetPosicion();
                DrawText("E: abrir", (int)p.x, (int)p.y - 16, 18, WHITE);
            }
        }
    }

    // La cuadricula del cofre abierto con los iconos de sus items (dibujar al final, encima de todo)
    void DibujarInterfaz() {
        for (Cofre* c : cofres) {
            if (!c->InterfazEstaAbierta()) continue;
            c->DibujarInterfaz();   // dibuja la cuadricula (y un "?" por item)
            for (int i = 0; i < Cofre::TOTAL_SLOTS; i++) {
                Item* item = c->GetItemEnSlot(i);
                if (item != nullptr) {
                    DrawRectangleRec(RectanguloDeSlot(i), Color{139, 105, 64, 255});   // tapa el "?"
                    DibujarIcono(*item, RectanguloDeSlot(i));
                }
            }
            DrawText("Clic en un objeto para tomarlo   -   E: cerrar", INTERFAZ_X, INTERFAZ_Y + 156, 18, WHITE);
        }
    }
};
