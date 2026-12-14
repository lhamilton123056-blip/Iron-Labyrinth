#pragma once
#include <vector>
#include <string>
#include <raylib.h>
#include "nivel.h"
#include "player.h"
#include "equipo.h"
#include "src/items/Cofre.h"
#include "src/items/Espada.h"
#include "src/items/ControlAcceso.h"
#include "src/items/Llave.h"
#include "src/items/Pocion.h"
#include "Puerta.h"

class ObjetosMapa {
private:
    static constexpr int INTERFAZ_X = 100;
    static constexpr int INTERFAZ_Y = 100;

    std::vector<Item*> sueltos;
    std::vector<Cofre*> cofres;
    std::vector<Puerta> puertas;
    Texture2D iconos[3];
    Texture2D iconoLlave;
    Texture2D iconoPocionGrande;        // cura 100
    Texture2D iconoPocionMediana;       // cura 50
    Texture2D iconoPocionPequena;       // cura 25
    Texture2D iconoPocionResistencia;   // resistencia
    Vector2 ultimoCentro;
    ControlAcceso acceso;

    static Espada* CrearEspada(int indice, Vector2 posicion) {
        static const MaterialEspada materiales[3] = {
            MaterialEspada::MADERA, MaterialEspada::PIEDRA, MaterialEspada::HIERRO
        };
        static const char* nombres[3] = {
            "Espada de madera", "Espada de piedra", "Espada de hierro"
        };
        return new Espada(indice + 1, nombres[indice], posicion, materiales[indice]);
    }

    // (fila, col) del primer cofre de cada habitacion que SI tiene chances de traer llave
    static bool CofreTraeLlave(Vector2 posicionCofre) {
        static const std::pair<int,int> COFRES_CON_LLAVE[] = {
            {7, 6}, {53, 5}, {88, 10}, {63, 51}, {36, 55}, {6, 52}, {1, 115}, {26, 109}
        };
        int fila = (int)(posicionCofre.y / TAM_CASILLA);
        int col  = (int)(posicionCofre.x / TAM_CASILLA);
        for (const auto& rc : COFRES_CON_LLAVE) {
            if (rc.first == fila && rc.second == col) return true;
        }
        return false;
    }

    static Rectangle RectanguloDeSlot(int i) {
        return {
            (float)(INTERFAZ_X + 10 + (i % Cofre::COLUMNAS) * 44),
            (float)(INTERFAZ_Y + 10 + (i / Cofre::COLUMNAS) * 44),
            40.0f, 40.0f
        };
    }

    void DibujarIcono(const Item& item, Rectangle destino) const {
        const Espada* e = dynamic_cast<const Espada*>(&item);
        if (e != nullptr) {
            int indice = (e->GetMaterial() == MaterialEspada::MADERA) ? 0 :
                        (e->GetMaterial() == MaterialEspada::PIEDRA) ? 1 : 2;
            Rectangle origen = { 0, 0, (float)iconos[indice].width, (float)iconos[indice].height };
            DrawTexturePro(iconos[indice], origen, destino, {0, 0}, 0.0f, WHITE);
            return;
        }

        const Llave* l = dynamic_cast<const Llave*>(&item);
        if (l != nullptr) {
            Rectangle origen = { 0, 0, (float)iconoLlave.width, (float)iconoLlave.height };
            DrawTexturePro(iconoLlave, origen, destino, {0, 0}, 0.0f, WHITE);
            return;
        }

        const Pocion* p = dynamic_cast<const Pocion*>(&item);
        if (p != nullptr) {
            Texture2D textura;
            if (p->GetTipo() == TipoPocion::RESISTENCIA) {
                textura = iconoPocionResistencia;
            } else if (p->GetCantidadCuracion() >= 100) {
                textura = iconoPocionGrande;
            } else if (p->GetCantidadCuracion() >= 50) {
                textura = iconoPocionMediana;
            } else {
                textura = iconoPocionPequena;
            }
            Rectangle origen = { 0, 0, (float)textura.width, (float)textura.height };
            DrawTexturePro(textura, origen, destino, {0, 0}, 0.0f, WHITE);
        }
    }

    static Vector2 CentroDeCasilla(Vector2 esquina) {
        return { esquina.x + TAM_CASILLA / 2.0f, esquina.y + TAM_CASILLA / 2.0f };
    }

public:
    ObjetosMapa() : ultimoCentro({0, 0}) {
        for (int i = 0; i < 3; i++) iconos[i] = Texture2D{};
    }

    ObjetosMapa(const ObjetosMapa&) = delete;
    ObjetosMapa& operator=(const ObjetosMapa&) = delete;

    ~ObjetosMapa() {
        for (Item* i : sueltos) delete i;
        for (Cofre* c : cofres) delete c;
    }

    void Crear(const Nivel& nivel) {
        std::vector<Vector2> posiciones = nivel.Objetos();
        for (size_t i = 0; i < posiciones.size(); i++) {
            sueltos.push_back(CrearEspada((int)(i % 3), posiciones[i]));
        }
        
        int idLlave = 100;
        for (Vector2 p : nivel.Llaves()) {
            sueltos.push_back(new Llave(idLlave++, "Llave", p));
        }

        int contador = 0;
        for (Vector2 p : nivel.Pociones()) {
            if (contador % 4 == 3) {
                sueltos.push_back(Pocion::CrearResistencia(200 + contador, "Pocion de resistencia", p, 30.0f));
            } else {
                static const int cantidades[3] = {100, 50, 25};
                static const char* nombres[3] = {"Pocion grande", "Pocion mediana", "Pocion pequena"};
                int idx = contador % 3;
                sueltos.push_back(Pocion::CrearCuracion(200 + contador, nombres[idx], p, cantidades[idx]));
            }
            contador++;
        }

        int indiceCofre = 0;
        for (Vector2 p : nivel.Cofres()) {
            const std::string idCerradura = "";   // cofres sin llave
            if (!idCerradura.empty()) acceso.RegistrarCerradura(idCerradura);
            Cofre* cofre = new Cofre(p, idCerradura);

            // Se conservan las espadas que ya tenia cada cofre.
            for (int k = 0; k < 3; k++) {
                cofre->ColocarItemEnSlot(k, CrearEspada(k, {0, 0}));
            }
            if (CofreTraeLlave(p)) {
                cofre->ColocarItemEnSlot(3, new Llave(900, "Llave", {0, 0}));
            }

            // Recompensas de pociones en cofres alternos para que el botin
            // no sea identico en todas las habitaciones. Slot 3 queda reservado
            // para la llave cuando corresponda.
            if (indiceCofre % 2 == 0) {
                const int curacion = (indiceCofre % 3 == 0) ? 25 :
                                     (indiceCofre % 3 == 1) ? 50 : 100;
                const char* nombre = (curacion == 100) ? "Pocion grande" :
                                     (curacion == 50) ? "Pocion mediana" : "Pocion pequena";
                cofre->ColocarItemEnSlot(4, Pocion::CrearCuracion(
                    400 + indiceCofre, nombre, {0, 0}, curacion));

                // Algunas habitaciones tambien guardan una pocion de resistencia.
                if (indiceCofre % 4 == 0) {
                    cofre->ColocarItemEnSlot(5, Pocion::CrearResistencia(
                        500 + indiceCofre, "Pocion de resistencia", {0, 0}, 30.0f));
                }
            }

            cofres.push_back(cofre);
            ++indiceCofre;
        }
        
        for (int i = 1; i <= 9; i++) {
            std::string token = "PB" + std::to_string(i);

            for (Vector2 p : nivel.BuscarPuerta(token)) {
                int fila = (int)(p.y / TAM_CASILLA);
                int columna = (int)(p.x / TAM_CASILLA);
                std::string id = "puerta_" + std::to_string(fila) + "_" + std::to_string(columna);
                acceso.RegistrarCerradura(id);
                puertas.push_back(Puerta(p, id));
            }
        }
    }

    void CargarTexturas() {
        iconos[0] = LoadTexture("assets/Items/espada_madera.png");
        iconos[1] = LoadTexture("assets/Items/espada_piedra.png");
        iconos[2] = LoadTexture("assets/Items/espada_hierro.png");
        for (Cofre* c : cofres) c->CargarTexturas();
        iconoLlave = LoadTexture("assets/Items/Llave.png"); 
        iconoPocionGrande = LoadTexture("assets/Items/Pocion_curacion_100.png");
        iconoPocionMediana = LoadTexture("assets/Items/Pocion_curacion_50.png");
        iconoPocionPequena = LoadTexture("assets/Items/Pocion_curacion_25.png");
        iconoPocionResistencia = LoadTexture("assets/Items/Pocion_resistencia.png");
    }

    void LiberarTexturas() {
        for (int i = 0; i < 3; i++) UnloadTexture(iconos[i]);
        for (Cofre* c : cofres) c->LiberarTexturas();
        UnloadTexture(iconoLlave);  
        UnloadTexture(iconoPocionGrande);
        UnloadTexture(iconoPocionMediana);
        UnloadTexture(iconoPocionPequena);
        UnloadTexture(iconoPocionResistencia);
    }

    int CantidadSueltos() const { return (int)sueltos.size(); }
    int CantidadCofres() const { return (int)cofres.size(); }
    Cofre* ObtenerCofre(int i) const { return cofres[i]; }
    ControlAcceso& ObtenerAcceso() { return acceso; }
    bool ChocaConPuertaBloqueada(Rectangle r) const {
        for (const Puerta& puerta : puertas) {
            if (acceso.EstaBloqueada(puerta.GetIdCerradura()) &&
                CheckCollisionRecs(r, puerta.ObtenerHitbox())) {
                return true;
            }
        }
        return false;
    }

    void Actualizar(const Jugador& jugador, Equipo& equipo) {
        ultimoCentro = jugador.ObtenerCentro();

        for (Cofre* c : cofres) {
            if (c->InterfazEstaAbierta() && !c->EstaCerca(ultimoCentro)) c->CerrarInterfaz();
        }

        if (jugador.QuiereRecoger()) {
            // Buscamos si hay alguna puerta todavia bloqueada justo al lado del jugador, revisamos EstaBloqueada()  para no detenernos
            // en una puerta que ya se abrio antes (asi no vuelve a pedir llave ni interrumpe el resto del if).
            Puerta* puertaCercana = nullptr;
            for (Puerta& puerta : puertas) {
                if (acceso.EstaBloqueada(puerta.GetIdCerradura()) && puerta.EstaCerca(ultimoCentro)) {
                    puertaCercana = &puerta;
                }
            }

            Cofre* cercano = nullptr;
            for (Cofre* c : cofres) {
                if (c->EstaCerca(ultimoCentro)) cercano = c;
            }

            // Prioridad al presionar E: primero puerta, despues cofre y si no hay ninguna de las dos se intenta recoger algo suelto del piso
            // asi, si el jugador esta parado entre una puerta y un cofre a la vez, la puerta gana y no se confunden las dos acciones.
            if (puertaCercana != nullptr) {
                if (!acceso.Desbloquear(puertaCercana->GetIdCerradura(), equipo.ObtenerInventario())) {
                    equipo.Avisar("Puerta cerrada: falta la llave");
                } else {
                    equipo.Avisar("Puerta abierta");
                }
            } else if (cercano != nullptr) {
                if (cercano->InterfazEstaAbierta()) {
                    cercano->CerrarInterfaz();
                } else {
                    cercano->AbrirInterfaz();
                }
            } else {
                Rectangle zona = jugador.ObtenerZonaInteraccion();
                for (size_t i = 0; i < sueltos.size(); i++) {
                    if (CheckCollisionPointRec(CentroDeCasilla(sueltos[i]->GetPosicion()), zona)) {
                        Item* item = sueltos[i];
                        item->Recolectar();
                        sueltos.erase(sueltos.begin() + i);
                        equipo.Guardar(item);
                        break;
                    }
                }
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vector2 mouse = GetMousePosition();
            for (Cofre* c : cofres) {
                if (!c->InterfazEstaAbierta()) continue;
                for (int i = 0; i < Cofre::TOTAL_SLOTS; i++) {
                    Item* item = c->GetItemEnSlot(i);
                    if (item != nullptr && CheckCollisionPointRec(mouse, RectanguloDeSlot(i))) {
                        c->RecolectarSlot(i, equipo.ObtenerInventario());
                        item->Recolectar();
                        equipo.Registrar(item);
                        break;
                    }
                }
            }
        }
    }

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

    void DibujarInventario(Equipo& equipo) const {
    const std::vector<Item*>& items = equipo.ObtenerInventario().ObtenerItems();
    DrawText("INVENTARIO (P para cerrar)", 100, 176, 20, WHITE);

    for (int i = 0; i < Cofre::TOTAL_SLOTS; i++) {
        Rectangle casilla = { (float)(100 + (i % Cofre::COLUMNAS) * 44),
                              (float)(200 + (i / Cofre::COLUMNAS) * 44), 40, 40 };
        DrawRectangleRec(casilla, Color{139, 105, 64, 255});
        if (i < (int)items.size()) DibujarIcono(*items[i], casilla);
      }
   }

    void DibujarInterfaz() {
        for (Cofre* c : cofres) {
            if (!c->InterfazEstaAbierta()) continue;
            c->DibujarInterfaz();
            for (int i = 0; i < Cofre::TOTAL_SLOTS; i++) {
                Item* item = c->GetItemEnSlot(i);
                if (item != nullptr) {
                    DrawRectangleRec(RectanguloDeSlot(i), Color{139, 105, 64, 255});
                    DibujarIcono(*item, RectanguloDeSlot(i));
                }
            }
            DrawText("Clic en un objeto para tomarlo   -   E: cerrar", INTERFAZ_X, INTERFAZ_Y + 156, 18, WHITE);
        }
    }
};