#include <raylib.h> // Libreria para desarrollo de videojuegos
#include <iostream>
#include <string>
#include <vector>
#include "nivel.h" // Nivel 1: mapa dibujado con las imagenes de assets/Mapa
#include "player.h"
#include "enemigo.h"      // Enemigo (hereda de Personaje) y BFS
#include "robot.h"         // Robot: otro tipo de enemigo (patrulla)
#include "equipo.h"         // inventario del jugador y su espada equipada
#include "objetos_mapa.h"  // espadas en el piso y cofre (clases de Chris en src/items)
#include "monticulos.h"    // monticulos de los que salen zombies mientras el jugador este cerca
#include "conversion.h"   // de pixeles a casillas del mapa
#include "ayuda.h"
#include "record.h"
#include "Objetivos.h"
#include "cola_turnos.h" // min-heap para ordenar los turnos de los enemigos

// ######################## ESTADO DEL JUEGO EN VENTANAS ##############
enum EstadoJuego{
    MENU = 0,
    JUGANDO,
    PAUSA,
    DERROTA, 
    SALIDA,
    VICTORIA
};


// ####################################################################
bool Boton(Rectangle area, const char* texto);
void DibujarMenu(Texture2D fondo, EstadoJuego &estado);
void jugando(EstadoJuego &estadoActual, Jugador &jugador, std::vector<Enemigo*> &enemigos, ObjetosMapa &objetos, Monticulos &monticulos, Equipo &equipo, const Mapa &mapa, float dt, Nivel &nivel, Camera2D &camara);
bool DibujarDerrota(EstadoJuego &estado);
void DibujarPausa(EstadoJuego &estado);
//########################################################################
// ##################################     MAIN     ################################# 
int puntos = 0;
int record = 0;
ArchivoRecord archivoRecord;
int main(){
    EstadoJuego estadoActual = MENU;
    
    std::string titulo = "Iron-Labyrinth";// titulo de la ventana
    //Inicializar la ventana
    InitWindow(1000, 600, titulo.c_str());
    Texture2D fondo = LoadTexture("assets/Ventanas/Menu.png");
    auto ventana_anchura = fondo.width;
    auto ventana_altura = fondo.height;
    SetWindowSize(ventana_anchura, ventana_altura);//adaptar tamaño de imagen a la ventana
    //Usar 60 FPS 
    SetTargetFPS(60);
    
    // Cargamos el nivel 1 (despues de InitWindow porque carga imagenes)
    Nivel nivel;
    nivel.CargarNivel1();

    //Creamos al jugador en la casilla de inicio del nivel (la P del dibujo)
    Vector2 inicio = nivel.InicioJugador();
    Jugador jugador(inicio.x, inicio.y, 200.0f);// el tercer argumento es la velocidad
    jugador.CargarTexturas(); // cargamos las texturas del jugador


    //Como el mapa es grande, necesitamos una camra que siga al jugador, 
    //existe la variable Camera2D, qu econ ayuda de target se posiciona en lo que debe de seguir, en este caso al jugador
    Camera2D camara = {0};

    camara.target = jugador.ObtenerCentro();

    camara.offset = {//dónde colocamos el objeto en la pantalla
        GetScreenWidth() / 2.0f,
        GetScreenHeight() / 2.0f
    };

    camara.rotation = 0.0f;//no queremos rotar en el mapa, asi que lo dejamos en cero
    camara.zoom = 1.0f;// poquito de zoom




    // El nivel como matriz de 0 y 1, para que el BFS calcule rutas
    Mapa mapa = nivel.ComoMatriz();

    // Lista de enemigos. Son punteros a Enemigo, asi la misma lista guarda zombies y robots
    // y cada uno se comporta a su manera (polimorfismo).
    std::vector<Enemigo*> enemigos;
    for(Vector2 aparicion : nivel.Enemigos()){   // un zombie en cada E (persigue)
        enemigos.push_back(new Enemigo(aparicion.x, aparicion.y, 90.0f, 12));// velocidad y vida
    }
    // Puntos de patrulla de los robots (las p del dibujo), convertidos a casillas
    std::vector<Casilla> puntosPatrulla;
    for(Vector2 p : nivel.PuntosPatrulla()){
        puntosPatrulla.push_back(PixelACasilla(p.x + 1.0f, p.y + 1.0f));
    }
    for(Vector2 aparicion : nivel.Robots()){     // un robot en cada R (patrulla)
        enemigos.push_back(new Robot(aparicion.x, aparicion.y, 70.0f, 12, puntosPatrulla));
    }

    // Monticulos: de cada M del mapa salen zombies mientras el jugador este cerca.
    // Sus zombies se agregan a 'enemigos' (por eso va antes de cargar las texturas de abajo)
    Monticulos monticulos;
    monticulos.Crear(nivel, mapa, enemigos);

    for(Enemigo *e : enemigos){
        e->CargarTexturas();
    }
    monticulos.CargarTexturas();

    // Objetos de Chris: espadas en el piso (las O) y un cofre (la C) del dibujo del nivel
    ObjetosMapa objetos;
    objetos.Crear(nivel);
    objetos.CargarTexturas();
    Equipo equipo;   // inventario del jugador y la espada que tiene equipada
    record = archivoRecord.leer();

    while (!WindowShouldClose() && estadoActual != SALIDA){//Mientras que la ventana no se cierre y no se pulse SALIR
        float dt = GetFrameTime();// obtiene el tiempo de cada frame, 
            //util para las animaciones, normalmente se calcula en segundos
        switch(estadoActual){
            case MENU:
                BeginDrawing();
                ClearBackground(BLACK);
                DibujarMenu(fondo, estadoActual);
                // if(estadoActual == JUGANDO){ // se presiono JUGAR: ajustamos la ventana al nivel
                //     SetWindowSize(nivel.Ancho(), nivel.Alto());
                // }
                break;
            case JUGANDO:
                jugando(estadoActual,jugador, enemigos, objetos, monticulos, equipo, mapa, dt, nivel, camara);
                if(!jugador.EstaVivo()){
                    estadoActual = DERROTA;    
                }
            break;
            case DERROTA:
                if(DibujarDerrota(estadoActual)){ 
                    jugador.Reiniciar();
                    puntos = 0;
                    for(Enemigo *e : enemigos){
                        e->Reiniciar();
                    }
                    monticulos.Reiniciar();   // los zombies de los monticulos vuelven a quedar apagados
                    estadoActual = JUGANDO;
                }
            break;
            case VICTORIA:
                BeginDrawing();
                ClearBackground(BLACK);
                DrawText("GANASTE!", GetScreenWidth() / 2 - 100, 150, 40, GREEN);
                if(Boton({GetScreenWidth() / 2.0f - 100, 260, 200, 40}, "SALIR")) estadoActual = SALIDA;
            break;
            case PAUSA:   
                DibujarPausa(estadoActual);
                break;
            case SALIDA:  // el ciclo termina solo (ver la condicion del while)
            break;
        }
        //Finalizamos el dibujo
        EndDrawing();

    }
    UnloadTexture(fondo);
    nivel.LiberarRecursos();// liberamos las texturas del nivel
    objetos.LiberarTexturas();// liberamos las imagenes de las espadas y del cofre
    monticulos.LiberarTexturas();// y la del monticulo
    jugador.LiberarRecursos();// liberamos las texturas del jugador
   
    for(Enemigo *e : enemigos){
        e->LiberarRecursos();// liberamos las texturas de los enemigos
        delete e;            // y los destruimos (los creamos con new)
    }
    CloseWindow();// Cerramos la ventana una sola vez, al terminar el ciclo
    return 0;
}

// #################################################################################
void jugando(EstadoJuego &estadoActual, Jugador &jugador, std::vector<Enemigo*> &enemigos, ObjetosMapa &objetos, Monticulos &monticulos, Equipo &equipo, const Mapa &mapa, float dt, Nivel &nivel, Camera2D &camara){
    jugador.Mover(dt);
    jugador.Chocar(nivel);
    if (objetos.ChocaConPuertaBloqueada(jugador.CajaDeChoque())) {
        jugador.DeshacerMovimiento();
    }
    jugador.ActualizarAnimacion(dt);
    camara.target = jugador.ObtenerCentro();

    equipo.Actualizar(dt);
    objetos.Actualizar(jugador, equipo);   // tecla E: recoger objetos / abrir el cofre; clic: tomar del cofre
    if (jugador.QuiereCurarse()) equipo.UsarPocion(TipoPocion::CURACION, jugador);
    if (jugador.QuiereResistencia()) equipo.UsarPocion(TipoPocion::RESISTENCIA, jugador);

    // Los enemigos se actualizan por prioridad: los mas cercanos al jugador actuan primero.
    Vector2 centro = jugador.ObtenerCentro();
    Casilla casillaJugador = PixelACasilla(centro.x, centro.y);
    monticulos.Actualizar(dt, mapa, centro);   // sacan zombies si el jugador esta cerca

    ColaTurnosEnemigos colaTurnos;
    colaTurnos.CargarEnemigosVivos(enemigos, centro);

    while (!colaTurnos.Vacia()) {
        Enemigo* e = colaTurnos.Siguiente();
        if (e == nullptr || !e->EstaVivo()) continue;

        // El jugador puede eliminar al enemigo antes de que llegue su turno.
        // Si ocurre, no se le permite pensar, moverse ni atacar en este frame.
        if (jugador.EstaAtacando() && !e->EstaInmune() &&
            CheckCollisionRecs(jugador.ObtenerZonaAtaque(), e->ObtenerHitbox())) {
            e->RecibirDano(equipo.Golpear());

            if (!e->EstaVivo()) {
                puntos += 100;
                if (puntos > record) {
                    record = puntos;
                    archivoRecord.guardar(record);
                }
            }
        }

        if (!e->EstaVivo()) continue;

        e->Pensar(mapa, casillaJugador);   // zombie: persigue. robot: patrulla (y persigue si te ve)
        e->Mover(dt);
        e->ActualizarAnimacion(dt);
        e->Atacar(jugador, dt);            // si esta pegado al jugador, le quita vida
    }

    BeginDrawing();
    ClearBackground(BLACK);

    // TODO lo que pertenece al mundo del juego
    BeginMode2D(camara);

    nivel.Dibujar();
    monticulos.Dibujar();   // los monticulos van sobre el piso y debajo de los personajes
    objetos.Dibujar();

    for(Enemigo *e : enemigos){
        e->Dibujar();
    }

    jugador.Dibujar();
    int llaves = 0, derrotados = 0;
    for(Item* item : equipo.ObtenerInventario().ObtenerItems()){
        if(dynamic_cast<Llave*>(item) != nullptr) llaves++;
    }
    for(Enemigo *e : enemigos){
        if(!e->EstaVivo()) derrotados++;
    }
    Objetivos objetivos;
    objetivos.Actualizar(llaves, derrotados);

    Vector2 s = nivel.Salida();
    if(s.x > 0){   // solo si el mapa tiene una "S"
        Rectangle salida = { s.x, s.y, (float)TAM_CASILLA, (float)TAM_CASILLA };
        DrawRectangleRec(salida, objetivos.SalidaAbierta() ? GREEN : MAROON);
        DrawText("SALIDA", (int)s.x + 4, (int)s.y + 24, 16, WHITE);
        if(objetivos.SalidaAbierta() && CheckCollisionRecs(salida, jugador.ObtenerHitbox())){
            estadoActual = VICTORIA;
        }
    }

    // La zona de ataque también usa coordenadas del mundo
    if(jugador.EstaAtacando()){
        DrawRectangleLinesEx(jugador.ObtenerZonaAtaque(), 2, RED);
    }

    EndMode2D();
    if(Boton({700, 10, 210, 40}, "PAUSAR")){// agregar boton de pausa
        estadoActual = PAUSA;
    }   

    // TODO lo que pertenece a la interfaz (coordenadas de pantalla)
    DrawText(jugador.EstaAtacando() ? "ATACANDO" : "quieto",
            10, 70, 20, YELLOW);

    DrawFPS(10, 10);
    DrawText(TextFormat("Puntos: %d  Record: %d", puntos, record), 200, 10, 20, WHITE);
    jugador.DibujarBarraVida(10, 42, 30, 16, 4);
    equipo.DibujarHUD(10, 98);
    objetos.DibujarInterfaz();
    objetivos.Dibujar(GetScreenWidth() - 240, 60);
    if (equipo.InventarioAbierto()) objetos.DibujarInventario(equipo);
   static bool verAyuda = false;
   static ArchivoAyuda archivoAyuda;
   static std::string ayuda = archivoAyuda.leer();

   if (IsKeyPressed(KEY_H)) verAyuda = !verAyuda;

   if (verAyuda) {
     DrawRectangle(100, 80, 700, 320, BLACK);
     DrawText(ayuda.c_str(), 120, 100, 20, WHITE);
    }
}

bool Boton(Rectangle area, const char* texto){
    Vector2 mouse = GetMousePosition();// obtiene la posicion del mouse de x y y
    bool encima = CheckCollisionPointRec(mouse, area); // comprobar si algun punto está encima
    Color color = DARKGRAY;
    if(encima){
        color = GRAY;
    }
    DrawRectangleRec(area, color);
    DrawText(texto, area.x + 65, area.y + 12, 20, WHITE);
    if(encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
        return true;
    }
    return false;
}

void DibujarMenu(Texture2D fondo, EstadoJuego &estado){
    DrawTexture(fondo, 0, 0, WHITE);
    DrawText("IRON LABYRINTH", 15, 20, 40, WHITE);
    if(Boton({15, 300, 200, 40}, "JUGAR")){
        estado = JUGANDO;
    }
    if(Boton({15, 360, 200, 40}, "SALIR")){
        estado = SALIDA;
    }
}
bool DibujarDerrota(EstadoJuego &estado){
    BeginDrawing();
    ClearBackground(BLACK);
    float centro = GetScreenWidth() / 2.0f;
    DrawText("HAS PERDIDO", (int)centro - 140, 150, 40, RED);
    bool reiniciar = Boton({centro - 100, 260, 200, 40}, "REINICIAR");
    if(Boton({centro - 100, 320, 200, 40}, "SALIR")){
        estado = SALIDA;
    }
    return reiniciar;
}


void DibujarPausa(EstadoJuego &estado){// ventana de pausa
    BeginDrawing();
    ClearBackground(BLACK);

    DrawText("JUEGO EN PAUSA", 300, 120, 40, WHITE);

    if(Boton({350, 230, 280, 45}, "CONTINUAR")){
        estado = JUGANDO;
    }

    if(Boton({350, 300, 280, 45}, "SALIR")){
        estado = MENU;
    }
}



void Nivel::CargarNivel1(){
    //Puertas
    texturas["PU1"] = LoadTexture("assets/Mapa/door_metal_gate_lock.png");
    texturas["PU2"] = LoadTexture("assets/Mapa/door_wood_handle.png");
    texturas["PU3"] = LoadTexture("assets/Mapa/door_wood_window_lit.png");
    texturas["PU4"] = LoadTexture("assets/Mapa/door_wood_window.png");

    //Pisos
    texturas["PI1"] = LoadTexture("assets/Mapa/floor_ground_dirt.png");
    texturas["PI2"] = LoadTexture("assets/Mapa/floor_ground_grass.png");
    texturas["PI3"] = LoadTexture("assets/Mapa/floor_ground_sand.png");
    texturas["PI4"] = LoadTexture("assets/Mapa/floor_stone_grate.png");
    texturas["PI5"] = LoadTexture("assets/Mapa/floor_stone_pattern_depth.png");
    texturas["PI6"] = LoadTexture("assets/Mapa/floor_stone_pattern_small_depth.png");
    texturas["PI7"] = LoadTexture("assets/Mapa/floor_stone_pattern_small.png");
    texturas["PI8"] = LoadTexture("assets/Mapa/floor_stone_pattern.png");
//##############
    texturas["PI9"] = LoadTexture("assets/Mapa/floor_stone_sand_grate.png");
    texturas["PI10"] = LoadTexture("assets/Mapa/floor_stone_sand_random_depth.png");
    texturas["PI11"] = LoadTexture("assets/Mapa/floor_stone_sand_random.png");
    texturas["PI12"] = LoadTexture("assets/Mapa/floor_stone_sand_trimsheet.png");
//##############
    texturas["PI13"] = LoadTexture("assets/Mapa/floor_stone_trimsheet.png");
    texturas["PI14"] = LoadTexture("assets/Mapa/floor_stone.png");
    texturas["PI15"] = LoadTexture("assets/Mapa/floor_tiles_blue_large.png");
    texturas["PI16"] = LoadTexture("assets/Mapa/floor_tiles_blue_small_damaged.png");
    texturas["PI17"] = LoadTexture("assets/Mapa/floor_tiles_blue_small.png");
//##############
    texturas["PI18"] = LoadTexture("assets/Mapa/floor_tiles_sand_large.png");
    texturas["PI19"] = LoadTexture("assets/Mapa/floor_tiles_sand_small_damaged.png");
    texturas["PI20"] = LoadTexture("assets/Mapa/floor_tiles_sand_small.png");
    texturas["PI21"] = LoadTexture("assets/Mapa/floor_tiles_tan_large.png");
    texturas["PI22"] = LoadTexture("assets/Mapa/floor_tiles_tan_small_damaged.png");
    texturas["PI23"] = LoadTexture("assets/Mapa/floor_tiles_tan_small.png");
//##############
    texturas["PI24"] = LoadTexture("assets/Mapa/floor_wood_planks_damaged.png");
    texturas["PI25"] = LoadTexture("assets/Mapa/floor_wood_planks_depth.png");
    texturas["PI26"] = LoadTexture("assets/Mapa/floor_wood_planks_wide_damaged.png");
    texturas["PI27"] = LoadTexture("assets/Mapa/floor_wood_planks_wide_depth.png");
    texturas["PI28"] = LoadTexture("assets/Mapa/floor_wood_planks_wide.png");
    texturas["PI29"] = LoadTexture("assets/Mapa/floor_wood_planks.png");

    //Paredes
    texturas["PA1"] = LoadTexture("assets/Mapa/wall_brick_sand_center_banner.png");
    texturas["PA2"] = LoadTexture("assets/Mapa/wall_brick_sand_center_depth.png");
    texturas["PA3"] = LoadTexture("assets/Mapa/wall_brick_sand_center.png");
    texturas["PA4"] = LoadTexture("assets/Mapa/wall_brick_small_sand_depth.png");
    texturas["PA5"] = LoadTexture("assets/Mapa/wall_brick_small_sand.png");
//##############
    texturas["PA6"] = LoadTexture("assets/Mapa/wall_brick_small_stone_depth.png");
    texturas["PA7"] = LoadTexture("assets/Mapa/wall_brick_small_stone.png");
    texturas["PA8"] = LoadTexture("assets/Mapa/wall_brick_stone_center_banner.png");
    texturas["PA9"] = LoadTexture("assets/Mapa/wall_brick_stone_center_depth.png");
    texturas["PA10"] = LoadTexture("assets/Mapa/wall_brick_stone_center.png");
//##############
    texturas["PA11"] = LoadTexture("assets/Mapa/wall_stone_depth.png");
    texturas["PA12"] = LoadTexture("assets/Mapa/wall_stone.png");
    texturas["PA13"] = LoadTexture("assets/Mapa/wall_wood_trimsheet.png");
//##############
    texturas["PA14"] = LoadTexture("assets/Mapa/wall_timber_structure_cross.png");
    texturas["PA15"] = LoadTexture("assets/Mapa/wall_timber_structure_diagonal.png");
    texturas["PA16"] = LoadTexture("assets/Mapa/wall_timber_structure_horizontal.png");
    texturas["PA17"] = LoadTexture("assets/Mapa/wall_timber_structure_vertical.png");
    texturas["PA18"] = LoadTexture("assets/Mapa/wall_timber_structure.png");
    texturas["PA19"] = LoadTexture("assets/Mapa/wall_timber.png");

    dibujo = {

        {"PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA16"},
        {"PA10","PI6"  ,"PI7" ,"PA10","PI7" ,"PI6","PI7","PI6","PA10","PI6","PI7","PA10","PI6","PI7","PI6","PI6","PI6","PI6","PI7","PI7","PI7","PI7","PI7","PI6"                ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27",   "PB1",      "PI3","PI3","PI3","PI3","PI3","PI3","PI3#","PA16","PI3","PI3", "PI3","PA16","PI3","PI3","PA16"},
        {"PA10","PI7"  ,"PI7" ,"PA10","PI7" ,"PI7","PI6","PI7","PA10","PI6","PI7","PA10","PI6","PA10","PI6","PI6","PI6","PI7","PI7","PI6","PI7","PI6","PI6","PI7"               ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PA10","PA10","PI27","PI27","PI27","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","PA19","PA19","PA19","PA19","PA19","PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PA10","PI7" ,"PI6","PI7","PI6","PA10","PI7","PI6","PA10","PI6","PA10","PI6","PI6","PI7","PI6","PI6","PI7","PI7","PI6","PI7","PI6"               ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PA10","PA10","PA10","PI27","PI27","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PA10","PI7" ,"PI6","PI7","PI6","PI7","PI7","PI6","PI6","PI6","PA10","PI6","PI6","PI6","PI7","PI7","PI6","PI7","PI6","PI6","PI7"                 ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PA10","PI27","PA10","PA10","PI27","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PA16","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PA10","PI6" ,"PI6","PI7","PA10","PA10","PA10","PA10","PI6","PI7","PI6","PA10","PA10","PA10","PA10","PI7","PI7","PI7","PI6","PI7","PI6"          ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PI27","PA10","PA10","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PA10","PI27","PI27","PA10","PA10","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI6" ,"PA10","PI6" ,"PI6","PA10","PI29","PI29","PI29","PI29","PA10","PI7","PA10","PI29","PI29","PI29","PI29","PA10","PI7","PI7","PI7","PI6","PI7"      ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PI27","PI27","PA10","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI6" ,"PA10","PI6" ,"PA10","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI6","PI7","PI7","PI6","PI7"    ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PA10","PI27","PI27","PI27","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PA10","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PA16"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PA10","PI6" ,"PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI7","PI7","PI7","PI6"   ,"PA10","","","","","","","","","","","","","",""                                                                                        ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27"  ,"PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PI7" ,"PA10","PI6" ,"PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI6","PI6","PI7","PI6"   ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PA10","PA10","PI7" ,"PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI7","PI7","PI7","PI6"   ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PA10","PI7" ,"PI6" ,"PI7","PA10", "PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI7","PI6","PI7","PI6","PI6"    ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16", "PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19"    ,"PA16","PI27","PI27","PI27","PI27","PI27","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PA16","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PA10","PI7" ,"PI6" ,"PI7","PI7","PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PI6","PI6","PI7","PI6","PI6","PI7"       ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27", "PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27"   ,"PI27","PI27","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                     ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PA10","PI7" ,"PI7" ,"PI6","PI7","PI6","PA10","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI7"   ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27", "PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27"    ,"PI27","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PA10","PI7" ,"PI6" ,"PI7","PI6","PI6","PI7","PA10","PI29","PI29","PI29","PI29","PI29"  ,"PA10","PI7","PI6","PI6","PI6","PI7","PI7","PI7","PI7"         ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16", "PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PA19"    ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PA16"        ,"PA16"},
        {"PA10","PI6"  ,"PA10","PA10","PI6" ,"PA10","PA10","PA10","PA10","PA10","PA10","PI29","PI29","PI29","PA10","PI7","PI6","PI7","PI7","PI7","PI7","PI7","PI7","PI7"        ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PI6" ,"PI6" ,"PA10","PI6","PI7","PI7","PI7","PI7",     "PA10","PI29","PA10","PA10","PI6","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PI7" ,"PI6" ,"PI7" ,"PA10","PI7","PI6","PI7","PI6","PI7","PI6",     "PA10","PI7","PA10","PI7","PI6","PI7","PI6","PI6","PI7","PI6","PI7","PI6"          ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA10","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI7"  ,"PA10","PA10","PI7" ,"PA10","PI6","PI7","PI6","PA10","PI7","PI6","PI6","PI7","PI6","PA10","PI6","PI7","PI6","PI7","PI7","PI6","PI7","PI6"               ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PA16","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PA10","PA10","PI6" ,"PA10","PI6","PI7","PI6","PA10","PI7","PI6","PI6","PI7","PI6","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI7","PI7"         ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PI7" ,"PI6" ,"PI6" ,"PA10","PI7","PI7","PI7","PA10","PI6","PI7","PI7","PI7","PI7","PA10","PI6","PI7","PI7","PI7","PI7","PI6","PI6","PI7"               ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA10","PA10","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PI7" ,"PI6" ,"PI6" ,"PA10","PI7","PI7","PI7","PA10","PI6","PI7","PI6","PI6","PI7","PA10","PI6","PI7","PI6","PA10","PI6","PI7","PI7","PI7"              ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PI27","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PI3"        ,"PA16"},
        {"PA10","PA10" ,"PA10","PA10","PA10","PA10","PI6","PI7","PI6","PA10","PI7","PI7","PI6","PI6","PI7","PA10","PI6","PI7","PI6","PA10","PI6","PI7","PI7","PI7"              ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA16","","","","",""                    ,"PA16","PI3","PA16","PI3","PA16","PI3","PA16","PI3","PA16"        ,"PA16"},
        {"PA10","PI6"  ,"PI7" ,"PI7" ,"PI6" ,"PI7","PI7","PI6","PI6","PA10","PI6","PI7","PI6","PI6","PI7","PA10","PI6","PI7","PI6","PA10","PI6","PI6","PI6","PI7"               ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA16","","","","","","","","","","","","",""                                                         ,"PA16","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI27","PI27","PA16","","","","",""                    ,"PA16","PI3","PI3" ,"PI3","PA16","PI3","PI3","PI3","PI3"        ,"PA16"},
        {"PA10","PI6"  ,"PI7" ,"PI6" ,"PI7" ,"PI7","PI7","PI6","PI6","PA10","PI6","PI6","PI7","PI7","PI7","PI7","PI7","PI6","PI6","PA10","PI7","PI7","PI7","PI7"                ,"PA10","","","","","","","","","","","","","",""                                                                                          ,"PA16","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PI27","PA19","","","","","","","","","","","","",""                                                         ,"PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","PA16","","","","",""                    ,"PA16","PA19","PA19","PA19","PA19","PA19","PA19","PA19","PB1"  ,"PA16"},  
      {"PA10","PB1"  ,"PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10" ,"PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                         "PA13","PA13","PA13","PA13","PA13","PA13","PA13","PB1","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13",        "PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","PA3","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI17","PA3","",""},
      //25 arriba 
        {"PA10","PI25","PI25","PA10","PI24","PA10","PI25","PI25","PA10","PI24","PI24","PI25","PI24","PI25","PI24","PI24","PI25","PI25","PI24","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                                  "PA3","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI17","PA3","",""},
        {"PA10","PI25","PI25","PA10","PI24","PA10","PI25","PI25","PA10","PI25","PI24","PI25","PI24","PI25","PI24","PI24","PI25","PI25","PI24","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                              "PA3","PA3","PA3","PI16","PI16","PA3","PA3","PA3","PA3","PA3","",""},
        {"PA10","PI25","PI25","PA10","PI24","PA10","PI25","PI24","PA10","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PI24","PI24","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                                  "PA3","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI17","PA3","",""},
        {"PA10","PI25","PI25","PA10","PI24","PA10","PI25","PI24","PA10","PA10","PI25","PI25","PI24","PI24","PI24","PI25","PA10","PA10","PI25","PI25","PA10","PA10","PI25","PI24","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                                   "PA3","PI16","PA3","PI16","PI16","PA3","PA3","PA3","PI17","PA3","",""},
        {"PA10","PI25","PI25","PA10","PI24","PI25","PI24","PA10","PI24","PI24","PI25","PI25","PI24","PI25","PI24","PI25","PI24","PI24","PA10","PI25","PI25","PI24","PI25","PI24","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PI2","PI2","PA13","PI2","PI2","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                              "PA3","PI16","PA3","PI16","PI16","PA3","PA3","PA3","PI17","PA3","",""},
        {"PA10","PI25","PA10","PA10","PI24","PI25","PI24","PA10","PI24","PI24","PI25","PI25","PI24","PI25","PI25","PI25","PI24","PI24","PA10","PI25","PI24","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PA10",                           "PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                               "PA3","PI16","PA3","PI16","PI16","PA3","PA3","PA3","PI17","PA3","",""},
        {"PA10","PI25","PI25","PI25","PI24","PI25","PA10","PI24","PI24","PI24","PI25","PI24","PI25","PI25","PI24","PI25","PI24","PI25","PI25","PA10","PI24","PI25","PA10","PI24","PI24","PI24","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI24","PI24","PI24","PI25","PA10","PI24","PA10",                           "PA13","PA13","PA13","PA13","PI2","PA13","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PA13","PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                          "PA3","PI16","PA3","PI16","PI16","PI16","PI16","PI16","PI17","PA3","",""},
        {"PA10","PI25","PI25","PI25","PI24","PI24","PA10","PI24","PI24","PI24","PI25","PI24","PI25","PI25","PI24","PI24","PI24","PI25","PI25","PA10","PI24","PI25","PI24","PA10","PI24","PI24","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI24","PI24","PI25","PA10","PI24","PI24","PA10",                           "PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                                                                                                 "PA3","PI16","PA3","PI16","PI16","PI16","PI16","PI16","PI17","PA3","",""},
        {"PA10","PI25","PI25","PI25","PI24","PA10","PI25","PI24","PA10","PA10","PA10","PA10","PI25","PI25","PA10","PA10","PA10","PA10","PI25","PI25","PA10","PI24","PI24","PI25","PA10","PI25","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PA10",                           "PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PA13","PA13","PA13","PA13","PA13","PA13","","","","","","","","","","","","","","","","","","",                                       "PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3",                         "PA3","PA3" ,"PA3","PA3","PA3","PA3","PA3","PA3","PI16"   ,"PA3","",""},
        {"PA10","PA10","PA10","PI24","PI25","PA10","PI25","PA10","PA10","PA10","PA10","PA10","PI25","PI24","PA10","PA10","PA10","PA10","PA10","PI25","PA10","PI24","PI24","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PA10",                           "PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                              "PA3","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI24","PI24","PA10","PI25","PA10","PA10","PA10","PA10","PA10","PI25","PI24","PA10","PA10","PA10","PA10","PA10","PI24","PA10","PI25","PI24","PI25","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PA10","PA10","PA10",                           "PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                              "PA3","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI24","PI24","PA10","PI25","PA10","PA10","PA10","PA10","PA10","PI25","PI24","PA10","PA10","PA10","PA10","PA10","PI25","PA10","PI25","PI24","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PA10",                           "PI2","PA13","PA13","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                            "PA3","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PI16","PA13","PA13","PI16","PA13","PA13","PA13","PA13","PA13","PA3","",""},
        {"PA10","PA10","PA10","PI24","PI24","PI25","PA10","PI25","PA10","PA10","PA10","PI24","PI25","PI24","PI24","PA10","PA10","PA10","PI24","PI25","PI25","PI24","PI24","PI25","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PA10",                           "PI2","PA13","PA13","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI3","PI3","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                            "PA3","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI24","PI25","PI24","PA10","PI25","PI24","PI25","PI25","PI24","PA10","PA10","PI24","PI25","PI24","PI24","PA10","PI25","PI25","PI24","PI24","PA10","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PA10",                           "PI2","PA13","PA13","PI2","PA13","PI2","PI2","PI2","PI2","PI3","PI3","PI3","PI3","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PA13","PA13","PA13","","","","","","","","","","","","","","","","","","",                                          "PA3","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI24","PA10","PI24","PA10","PI25","PA10","PI25","PI25","PI24","PA10","PA10","PI24","PI25","PI24","PA10","PI24","PI24","PI24","PI24","PI24","PA10","PI25","PI25","PI25","PA10","PA10","PI25","PI25","PA10","PA10","PI25","PI25","PI25","PA10","PI25","PI25","PA10",                           "PI2","PA13","PA13","PI2","PI2","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                      "PA3","PI16","PI16","PI16","PA13","PI16","PA13","",""        ,"PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI24","PA10","PI24","PA10","PI25","PA10","PI25","PI25","PI24","PI24","PI25","PI24","PI25","PI24","PA10","PI25","PI25","PI24","PI24","PA10","PI24","PI24","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PI25","PI25","PA10","PI25","PA10",                           "PI2","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PA13","PA13","PA13","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                       "PA3","PI16","PI16","PI16","PA13","PI16","PA13","",""        ,"PA13","PI16","PI16" ,"PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PA10","PI24","PA10","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PA10","PI25","PI25","PA10","PA10","PA10","PI24","PI25","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PA10","PI25","PA10",                           "PI2","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                             "PA3","PI16","PI16","PI16","PA13","PI16","PI16","PA13","PA13","PI16","PI16","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI16","PI16","PA13","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PA10","PI24","PA10","PI25","PI24","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI24","PI24","PA10","PA10","PA10","PA10","PI25","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PA10",                           "PI2","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                             "PA3","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PA10","PI24","PI24","PI25","PI24","PA10","PI24","PI24","PI24","PI24","PI25","PI24","PI24","PI24","PI24","PA10","PA10","PA10","PA10","PI25","PI24","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PI25","PI25","PI25","PA10",                           "PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                               "PA3","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PI25","PI24","PI24","PI25","PI24","PA10","PI24","PI24","PI24","PI24","PI25","PI24","PI24","PI24","PI24","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PA10","PI25","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10",                           "PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                               "PA3","PA13","PA13","PA13","PA13","PI16","PI16","PA13","PA13","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PA13","PA13","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PI25","PA10","PI24","PI25","PI24","PA10","PI24","PA10","PA10","PI24","PI25","PI24","PI24","PI24","PI24","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                       "PA3","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PA13","PI16","PA13","PA13","PI16","PI16","PI16","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PI25","PA10","PI24","PI25","PI24","PA10","PI24","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                    "PA3","PA13","PI16","PA13","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PA13","PI16","PI16","PA13","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PI25","PI25","PA10","PI24","PI25","PI24","PA10","PI24","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                 "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PI16","PI16","PA13","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PA13","PA13","PI16","PA3","",""},
        {"PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI24","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PI25","PA10","PI25","PI24","PI24","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                 "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PA13","PI16","PA13","PI16","PI16","PA13","PA13","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PA13","PI16","PA3","",""},
        {"PA10","PI24","PI25","PI25","PI25","PI24","PA10","PI25","PI25","PI24","PI24","PI24","PI24","PA10","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PI24","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PI2","PA13","","","","","","","","","","","","","","","","","","",                                "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PA13","PA13","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PI24","PI25","PI25","PI24","PI24","PA10","PI25","PI25","PI24","PI24","PI24","PI24","PI24","PA10","PA10","PA10","PA10","PI24","PI25","PI25","PI24","PI24","PA10","PA10","PI25","PI25","PI25","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PI2","PA13","","","","","","","","","","","","","","","","","","",                                "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PA13","PA13","PA13","PA13","PA13","PA13","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PI24","PI25","PI25","PI24","PI24","PA10","PI25","PI25","PA10","PI24","PI24","PI24","PI24","PI25","PI24","PI24","PA10","PI24","PI25","PI25","PI24","PI24","PA10","PA10","PA10","PA10","PI25","PI25","PI25","PI25","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PI2","PA13","","","","","","","","","","","","","","","","","","",                                "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PI24","PI25","PI25","PI24","PI24","PA10","PI25","PI25","PA10","PI24","PI24","PI24","PI24","PI25","PI24","PI24","PI24","PI24","PI25","PI25","PI24","PI24","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PI2","PA13","","","","","","","","","","","","","","","","","","",                                "PA3","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PA13","PI16","PA13","PI16","PI16","PI16","PI16","PA3","",""},
        {"PA10","PI25","PI25","PI24","PI25","PI25","PI25","PI25","PI24","PA10","PI24","PI24","PI24","PI24","PI25","PI24","PI24","PI24","PI24","PI25","PI25","PI24","PI24","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10","PA10",                           "PI2","PA13","PA13","PA13","PI2","PI2","PI2","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI2","PI2","PI2","PI2","PI2","PA13","","","","","","","","","","","","","","","","","","",                                 "PA3","PA13","S","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PA13","PA13","PI16","PI16","PI16","PI16","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PA13","PI16","PI16","PI16","PI16","PA3","",""},
      //55 ariba
        {"PA10","PB1","PA4" ,"PA4" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA4" ,"PA4" ,"PA5" ,"PA5" ,"PA5" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA5" ,"PA5","PA5","PA5","PA5","PA5","PA5","PA5","PA4","PA4","PA4","PA12",                                     "PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA12","PA11","PA12","PA12","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11",       "PB1", "PA11","    ","","","","","","","","","","","","","","","","",""   ,          "PA3","PA3","PI29"   ,"PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","PA3","","",},//
        {"PA5","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PI22","PA11","PI22","PI22","PA11","PI22","PA11","PI22","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PI22","PI22","PA11","PI23","PI22","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",              "PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI23","PA11","PI22","PI22","PI22","PA11","PI22","PA11","PI22","PA11","PI22","PA11","PA11","PI22","PA11","PI22","PA11","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA12","PI23","PA11","PI22","PA11","PI22","PA11","PI22","PI22","PI22","PA11","PI22","PI22","PA11","PI22","PA11","PI22","PA11","PI23","PA11","PI23","PA11","PI23","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA12","PI23","PA11","PI22","PA11","PI22","PI22","PI22","PI22","PA11","PA11","PI22","PI22","PA11","PI22","PI22","PI22","PA11","PA11","PA11","PI22","PA11","PI23","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29","PI29","PI29","PA9","PA9","PA9","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA12","PI23",     "PI22","PA11","PA11","PI22","PI22","PA11","PA11","PI22","PA11","PI23","PA11","PA11","PA11","PA11","PA11","PA11","PI23","PI22","PI22","PA11","PI23","PI22","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PA9",   "PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA12","PA11","PI22","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PI22","PI23","PI23","PI22","PI22","PI22","PI23","PI22","PI22","PA11","PI22","PA11","PA11","PA11","PA11","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PA9","PA9","PI29" ,"PI29","PI29","PI29","PI29","PI29","PI29","PA9",  "PI29","PA9","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA12","PA11","PI22","PA11","PI22","PA11","PA11","PA11","PA11","PI22","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PA11","PI22","PA11","PI22","PI22","PI22","PI22","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PA9","PI29","PI29","PI29","PI29","PI29","PA9",   "PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PA11","PI22","PA11","PI22","PI23","PI23","PA11","PI22","PI22","PA11","PA11","PI23","PI22","PI22","PI23","PI22","PA11","PI22","PA11","PA11","PA11","PA11","PI22","PA11","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"  ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9","PA9","PA9","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PI22","PI22","PI22","PI22","PA11","PA11","PA11","PI22","PA11","PA11","PA11","PI23","PA11","PA11","PA11","PI22","PA11","PI22","PA11","PI22","PI22","PA11","PI22","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"  ,"PI29","PA9","PI29","PI29","PI29","PA9","PA9","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PA13","PA13","PI11","PA13","PA13","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PA11","PI23","PI22","PI22","PA11","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PA11","PI22","PA11","PI22","PI22","PA11","PA11","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"  ,"PI29","PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PI11","PI11","PA13","PA13","PA13","PI11","PA13","PA13","PA13","PI11","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PA13","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PA11","PI22","PA11","PI23","PA11","PI22","PI22","PI22","PA11","PA11","PI22","PA11","PI22","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"  ,"PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PI11","PA13","PA13","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PA11","PI22","PA11","PI23","PA11","PA11","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PA11","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"   ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11",                                                             "PA5","","","","","","","","",""           ,"PA11","PI22","PI22","PA11","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PI22","PI22","PA11","PI23","PA11","PI22","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"   ,"PI29","PA9","PA9","PA9","PA9","PI29","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA12","PA11","PI22","PI22","PI22","PA11","PI22","PA11","PI22","PI22","PI22","PA11","PI22","PI23","PI23","PA11","PI22","PA11","PI22","PA11","PA11","PA11","PA11","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"   ,"PI29","PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA12","PA11","PI22","PA11","PA11","PA11","PA11","PA11","PI22","PA11","PA11","PA11","PI22","PA11","PA11","PA11","PI22","PA11","PI22","PA11","PI22","PI22","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9"   ,"PI29","PA9","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PA9"},
        {"PA5","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA12","PA11","PI22","PA11","PI23","PI22","PI22","PI22","PI22","PA11","PI22","PI22","PI22","PA11","PI23","PA11","PI22","PI22","PI22","PA11","PA11","PA11","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PA9","PA9","PI29"  ,"PA9","PA9","PA9","PA9"     ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9","PA9","PI29","PA9"},
        {"PA5","PA5" ,"PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA13","PA13","PA13","PI11","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA12","PA11","PI22","PA11","PI23","PA11","PA11","PI22","PI22","PA11","PI22","PA11","PA11","PA11","PI22","PI23","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PI29","PA9","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29","PA9"},
        {"PA5","PA5" ,"PI11","PI11","PI11","PI11","PA13","PA13","PI11","PA13","PA13","PA13","PI11","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA12","PI22","PI22","PA11","PI23","PA11","PI22","PI22","PI22","PA11","PI22","PA11","PI22","PI22","PI22","PI23","PA11","PI22","PI22","PI22","PI22","PA11","PI22","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PA9","PI29","PI29","PA9","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PA9","PA9","PI29","PI29","PI29","PA9","PI29","PA9"},
        {"PA5","PA5" ,"PI11","PI11","PI11","PI11","PI11","PA13","PI11","PA13","PA13","PA13","PI11","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PI22","PA11","PI22","PA11","PI22","PA11","PA11","PA11","PA11","PA11","PI22","PA11","PA11","PI23","PA11","PA11","PA11","PA11","PI22","PA11","PI23","PA11","PI22","PA11","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PI29","PI29","PA9","PI29","PI29","PA9","PI29","PA9"},
        {"PA5","PA5" ,"PI11","PA13","PI11","PI11","PI11","PA13","PI11","PI11","PA13","PI11","PI11","PA13","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PA13","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PA11","PA11","PA11","PA11","PI22","PI22","PI22","PI22","PA11","PA11","PI23","PI23","PA11","PA11","PA11","PA11","PA11","PI23","PA11","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PA9","PI29","PI29","PA9","PA9","PI29","PI29","PA9"},
        {"PA5","PA5" ,"PI11","PA13","PI11","PI11","PI11","PA13","PA13","PI11","PI11","PI11","PA13","PA13","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PI22","PI22","PA11","PA11","PI22","PA11","PI22","PI22","PA11","PA11","PI23","PI22","PA11","PA11","PI22","PI22","PI23","PI23","PA11","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PA9","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9",              "PA9"},
        {"PA5","PA5" ,"PI11","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PI11","PA13","PA13","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PI22","PI22","PI22","PA11","PI23","PA11","PA11","PI22","PA11","PA11","PA11","PA11","PA11","PI22","PI23","PA11","PA11","PI22","PA11","PA11","PA11","PA11","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PI29","PI29","PI29","PA9","PI29","PI29","PI29"   ,"PI29","PA9","PI29","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29",   "PI29", "PA9"},
        {"PA4","PA5" ,"PI11","PA13","PA13","PA13","PI11","PI11","PI11","PA13","PI11","PA13","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PA11","PA11","PI22","PA11","PI23","PA11","PA11","PI22","PI22","PI22","PA11","PA11","PA11","PA11","PI23","PA11","PA11","PI22","PI23","PI23","PI22","PI22","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PA9","PA9","PA9"  ,"PA9","PA9","PA9","PA9","PA9","PI29",       "PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA5" ,"PI11","PA13","PA13","PA13","PA13","PI11","PI11","PA4" ,"PI11","PA5" ,"PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11",                                                             "PA4","","","","","","","","",""           ,"PA11","PI22","PI22","PA11","PI22","PA11","PI23","PI23","PI23","PI22","PA11","PI22","PI22","PI22","PI22","PI22","PI23","PA11","PA11","PA11","PI23","PA11","PA11","PA11","PI22","PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29", "PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29", "PA9"},
        {"PA4","PA5" ,"PA5" ,"PI11","PI11","PI11","PA13","PI11","PI11","PA4" ,"PI11","PA5" ,"PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA4","PA5","PA5","PA5","PA5","PA4","PA5","PA5","PA5","PA4","PA11","PA12","PA12","PA12","PA12"          ,"PA12","PA12","PA12","PA12","PB1","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12","PA12",                                   "PA12","","","","","","","","","","","","","","","","","","",                 "PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29", "PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29", "PA9"},
        {"PA4","PA5" ,"PA5" ,"PI11","PI11","PI11","PA13","PI11","PI11","PA4" ,"PI11","PA5" ,"PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA4"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29", "PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PA9","PI29", "PA9"},
        {"PA4","PA13","PA5" ,"PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PA5" ,"PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA4"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PA9","PA9","PA9","PA9","PA9"     ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PA9","PI29","PI29", "PA9"},
        {"PA4","PA13","PA5" ,"PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PA5" ,"PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA4"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PA9" ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29", "PA9"},
        {"PA4","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA5" ,"PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PI11","PA5"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PA9" ,"PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PA5" ,"PI11","PI11","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PI11","PA13","PA13","PA13","PI11","PA5"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PA9" ,"PI29","PA9","PI29","PI29","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29","PI29","PA9","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PA5" ,"PI11","PI11","PA13","PI11","PI11","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PA13","PA13","PI11","PA5"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PA9" ,"PI29","PA9","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PA5" ,"PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PA4"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PA9" ,"PI29","PA9","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PA5" ,"PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PI11","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PA13","PI11","PI11","PI11","PI11","PI11","PA4"                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","",                                               "PA9","PI29","PA9","PA9","PA9","PA9"    ,"PI29","PI29","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PA9","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29","PI29", "PA9"},
        {"PA4","PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA4" ,"PA5" ,"PA5" ,"PA4" ,"PA5" ,"PA4" ,"PA5" ,"PA5" ,"PA5" ,"PA5" ,"PA4","PA4","PA4"                                                                                                                  ,"","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","","", "PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PI29","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9","PA9",                                 "PA9"} 
    };

    //Habitación 1


    ColocarEntidad(27, 111, "P");// PARA PONER AL JUGADOR EN LA HABITACIÓN 1 ES CON (1,1, "P")
    ColocarEntidad(2, 20, "O");
    ColocarEntidad(9, 2, "O");
    ColocarEntidad(21, 4, "E");
    ColocarEntidad(8, 8, "E");
    ColocarEntidad(24, 7, "E");
    ColocarEntidad(7, 6, "C");
    ColocarEntidad(24, 8, "C");


    // /* Para probar las llaves, puertas y objetivos
    // ColocarEntidad(3, 1, "K");
    // ColocarEntidad(5, 1, "PB1");
    // ColocarEntidad(5, 2, "PB1");
    // ColocarEntidad(1, 2, "S"); */

    // //Habitación 2
    ColocarEntidad(30, 2, "O");
    ColocarEntidad(34, 6, "O");
    ColocarEntidad(33, 33, "O");
    ColocarEntidad(33, 34,"E");
    ColocarEntidad(47, 4, "E");
    ColocarEntidad(47, 3, "E");
    ColocarEntidad(50, 1, "E");
    ColocarEntidad(50, 2, "E");
    ColocarEntidad(50, 3, "E");
    ColocarEntidad(30, 11, "C");
    ColocarEntidad(53, 5, "C");
    ColocarEntidad(32, 23, "C");

    // // //Habitación 3
    ColocarEntidad(69, 2, "O");
    ColocarEntidad(61, 8, "O");
    ColocarEntidad(87, 24, "O");
    ColocarEntidad(56, 25, "O");
    ColocarEntidad(61, 6, "C");
    ColocarEntidad(61, 13, "C");
    ColocarEntidad(88, 10, "C");
    ColocarEntidad(88, 29, "C");
    ColocarEntidad(80, 1,  "E");
    ColocarEntidad(80, 2, "E");
    ColocarEntidad(80, 3, "E");
    ColocarEntidad(80, 4, "E");
    ColocarEntidad(80, 5, "E");
    ColocarEntidad(62, 6, "E");
    ColocarEntidad(62, 7, "E");
    ColocarEntidad(62, 8, "E");
    ColocarEntidad(62, 9, "E");
    ColocarEntidad(62, 10, "E");
    ColocarEntidad(88, 28, "E");
    ColocarEntidad(88, 27, "E");

    // // //Habitación 4

    ColocarEntidad(60, 41, "O");
    ColocarEntidad(56, 46, "O");
    ColocarEntidad(63, 51, "C");
    ColocarEntidad(64, 59, "C");
    ColocarEntidad(60, 43, "E");
    ColocarEntidad(61, 43, "E");
    ColocarEntidad(62, 43, "E");
    ColocarEntidad(63, 43, "E");
    ColocarEntidad(64, 43, "E");
    ColocarEntidad(65, 43, "E");
    ColocarEntidad(66, 43, "E");
    ColocarEntidad(67, 43, "E");
    ColocarEntidad(68, 43, "E");
    ColocarEntidad(64, 60, "E");
    // ColocarEntidad(65, 60, "E");
    // ColocarEntidad(66, 60, "E");
    // ColocarEntidad(67, 60, "E");
    // ColocarEntidad(68, 60, "E");
    // ColocarEntidad(68, 59, "E");
    // ColocarEntidad(67, 59, "E");
    // ColocarEntidad(67, 58, "E");
    // ColocarEntidad(68, 58, "E");
    // ColocarEntidad(68, 57, "E");
    // ColocarEntidad(67, 57, "E");

    // // //Habitación 5

    ColocarEntidad(36, 55, "C");

    ColocarEntidad(36, 45, "O");
    ColocarEntidad(37, 43, "O");

    ColocarEntidad(36, 41, "E");
    ColocarEntidad(36, 42, "E");
    ColocarEntidad(36, 43, "E");
    ColocarEntidad(35, 41, "E");
    ColocarEntidad(35, 42, "E");
    ColocarEntidad(35, 43, "E");
    ColocarEntidad(34, 41, "E");
    ColocarEntidad(34, 42, "E");
    ColocarEntidad(34, 43, "E");
    ColocarEntidad(33, 41, "E");
    ColocarEntidad(33, 42, "E");
    ColocarEntidad(33, 43, "E");
    // ColocarEntidad(37, 45, "E");
    // ColocarEntidad(37, 46, "E");
    // ColocarEntidad(37, 47, "E");
    // ColocarEntidad(37, 48, "E");
    // ColocarEntidad(37, 49, "E");
    // ColocarEntidad(37, 50, "E");
    // ColocarEntidad(37, 51, "E");
    // ColocarEntidad(37, 52, "E");
    // ColocarEntidad(37, 52, "E");
    // ColocarEntidad(37, 53, "E");
    // ColocarEntidad(37, 54, "E");
    // ColocarEntidad(37, 56, "E");
    // ColocarEntidad(36, 36, "E");


    // // //Habitación 6
    ColocarEntidad(6, 52, "C");
    ColocarEntidad(12, 64, "R");
    ColocarEntidad(12, 65, "R");
    ColocarEntidad(12, 66, "R");
    ColocarEntidad(12, 67, "R");
    ColocarEntidad(12, 68, "R");
    ColocarEntidad(12, 69, "R");
    ColocarEntidad(12, 70, "R");
    ColocarEntidad(12, 71, "R");
    ColocarEntidad(12, 72, "R");
    ColocarEntidad(12, 73, "R");
    ColocarEntidad(12, 74, "R");
    ColocarEntidad(12, 75, "R");
    ColocarEntidad(12, 76, "R");
    ColocarEntidad(12, 77, "R");
    ColocarEntidad(12, 78, "R");
    ColocarEntidad(13, 64, "R");
    ColocarEntidad(13, 65, "R");
    ColocarEntidad(13, 66, "R");
    ColocarEntidad(13, 67, "R");
    ColocarEntidad(13, 68, "R");
    ColocarEntidad(13, 69, "R");
    ColocarEntidad(13, 70, "R");
    ColocarEntidad(13, 71, "R");
    ColocarEntidad(13, 72, "R");
    ColocarEntidad(13, 73, "R");
    ColocarEntidad(13, 74, "R");
    ColocarEntidad(13, 75, "R");
    ColocarEntidad(13, 76, "R");
    ColocarEntidad(13, 77, "R");
    ColocarEntidad(13, 78, "R");

    ColocarEntidad(21, 41, "E");
    ColocarEntidad(19, 41, "E");
    ColocarEntidad(18, 41, "E");
    ColocarEntidad(17, 41, "E");
    ColocarEntidad(16, 41, "E");
    ColocarEntidad(15, 41, "E");
    ColocarEntidad(14, 41, "E");

    ColocarEntidad(21, 42, "E");
    ColocarEntidad(19, 42, "E");
    ColocarEntidad(18, 42, "E");
    ColocarEntidad(17, 42, "E");
    ColocarEntidad(16, 42, "E");

    //Habitación 7
    ColocarEntidad(1, 115, "C");
    ColocarEntidad(2, 115, "R");
    ColocarEntidad(3, 115, "R");
    ColocarEntidad(1, 116, "R");
    ColocarEntidad(2, 116, "R");

    ColocarEntidad(4, 116, "R");

    ColocarEntidad(5, 115, "R");
    ColocarEntidad(6, 115, "R");
    ColocarEntidad(5, 116, "R");
    ColocarEntidad(6, 116, "R");
    ColocarEntidad(7, 115, "R");

    ColocarEntidad(8, 115, "R");
    ColocarEntidad(9, 115, "R");
    ColocarEntidad(10, 115, "R");
    ColocarEntidad(8, 116, "R");
    ColocarEntidad(9, 116, "R");


    //Habitación 8
    ColocarEntidad(26, 109, "C");
    ColocarEntidad(35, 107, "C");

    ColocarEntidad(28, 111, "O");

    ColocarEntidad(25, 111, "E");
    ColocarEntidad(26, 111, "E");
    ColocarEntidad(27, 111, "E");
    ColocarEntidad(35, 116, "E");
    ColocarEntidad(35, 115, "E");
    ColocarEntidad(36, 115, "E");
    ColocarEntidad(36, 116, "E");
    ColocarEntidad(43, 95,  "E");
    ColocarEntidad(44, 95,  "E");
    ColocarEntidad(43, 96,  "E");
    ColocarEntidad(44, 96,  "E");
    // ColocarEntidad(43, 97,  "E");
    // ColocarEntidad(44, 97,  "E");
    // ColocarEntidad(43, 98,  "E");
    // ColocarEntidad(44, 98,  "E");
    // ColocarEntidad(43, 99,  "E");
    // ColocarEntidad(44, 99,  "E");
    // ColocarEntidad(50, 89,  "E");
    // ColocarEntidad(50, 88,  "E");
    // ColocarEntidad(49, 89,  "E");
    // ColocarEntidad(49, 88,  "E");
    // ColocarEntidad(48, 89,  "E");
    // ColocarEntidad(48, 88,  "E");

    ColocarEntidad(40, 94, "R");
    ColocarEntidad(40, 93, "R");
    ColocarEntidad(41, 94, "R");
    ColocarEntidad(41, 93, "R");
    ColocarEntidad(39, 93, "R");
    ColocarEntidad(39, 92, "R");
    ColocarEntidad(42, 93, "R");
    ColocarEntidad(42, 92, "R");

    
    // Pociones sueltas: se colocan en zonas de paso y cerca de encuentros.
    // ColocarEntidad solo acepta casillas de piso (PI), por lo que no bloquean
    // el movimiento ni aparecen dentro de paredes.
    ColocarEntidad(3, 2, "V");    // sector norte, curacion grande
    ColocarEntidad(12, 5, "V");   // pasillo de la primera zona
    ColocarEntidad(29, 4, "V");   // zona de combate de la habitacion 3
    ColocarEntidad(35, 48, "V");  // habitacion central
    ColocarEntidad(58, 5, "V");   // zona inferior izquierda
    ColocarEntidad(70, 55, "V");  // zona inferior central
    ColocarEntidad(28, 112, "V"); // cerca del punto de inicio del jugador
    ColocarEntidad(60, 90, "V");  // habitacion derecha inferior

    //Habitación 9






}