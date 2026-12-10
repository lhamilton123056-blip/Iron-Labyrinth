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
#include "conversion.h"   // de pixeles a casillas del mapa

// ######################## ESTADO DEL JUEGO EN VENTANAS ##############
enum EstadoJuego{
    MENU = 0,
    JUGANDO,
    PAUSA,
    DERROTA, 
    SALIDA
};


// ####################################################################
bool Boton(Rectangle area, const char* texto);
void DibujarMenu(Texture2D fondo, EstadoJuego &estado);
void jugando(Jugador &jugador, std::vector<Enemigo*> &enemigos, ObjetosMapa &objetos, Equipo &equipo, const Mapa &mapa, float dt, Nivel &nivel, Camera2D &camara);
bool DibujarDerrota(EstadoJuego &estado);
//########################################################################
// ##################################     MAIN     ################################# 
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
    for(Enemigo *e : enemigos){
        e->CargarTexturas();
    }

    // Objetos de Chris: espadas en el piso (las O) y un cofre (la C) del dibujo del nivel
    ObjetosMapa objetos;
    objetos.Crear(nivel);
    objetos.CargarTexturas();
    Equipo equipo;   // inventario del jugador y la espada que tiene equipada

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
                jugando(jugador, enemigos, objetos, equipo, mapa, dt, nivel, camara);
                if(!jugador.EstaVivo()){
                    estadoActual = DERROTA;    
                }
            break;
            case DERROTA:
                if(DibujarDerrota(estadoActual)){ 
                    jugador.Reiniciar();
                    for(Enemigo *e : enemigos){
                        e->Reiniciar();
                    }
                    estadoActual = JUGANDO;
                }
            break;
            case PAUSA:   // todavia sin pantalla
            case SALIDA:  // el ciclo termina solo (ver la condicion del while)
            break;
        }
        //Finalizamos el dibujo
        EndDrawing();

    }
    UnloadTexture(fondo);
    nivel.LiberarRecursos();// liberamos las texturas del nivel
    objetos.LiberarTexturas();// liberamos las imagenes de las espadas y del cofre
    jugador.LiberarRecursos();// liberamos las texturas del jugador
    for(Enemigo *e : enemigos){
        e->LiberarRecursos();// liberamos las texturas de los enemigos
        delete e;            // y los destruimos (los creamos con new)
    }
    CloseWindow();// Cerramos la ventana una sola vez, al terminar el ciclo
    return 0;
}

// #################################################################################
void jugando(Jugador &jugador, std::vector<Enemigo*> &enemigos, ObjetosMapa &objetos, Equipo &equipo, const Mapa &mapa, float dt, Nivel &nivel, Camera2D &camara){
    jugador.Mover(dt);
    jugador.Chocar(nivel);
    jugador.ActualizarAnimacion(dt);
    camara.target = jugador.ObtenerCentro();

    equipo.Actualizar(dt);
    objetos.Actualizar(jugador, equipo);   // tecla E: recoger objetos / abrir el cofre; clic: tomar del cofre

    // Los enemigos piensan segun su tipo: casilla del jugador -> ruta del BFS -> caminar
    Vector2 centro = jugador.ObtenerCentro();
    Casilla casillaJugador = PixelACasilla(centro.x, centro.y);
    for(Enemigo *e : enemigos){
        if(!e->EstaVivo()) continue;   // los enemigos muertos ya no hacen nada

        // Si el jugador esta atacando y su golpe toca al enemigo, le quita vida.
        // Puño: 1. Con espada equipada: el daño de la espada (y gasta 1 de durabilidad).
        // Solo cuenta si el enemigo no esta inmune, para no gastar la espada en golpes que no hacen nada.
        if(jugador.EstaAtacando() && !e->EstaInmune() && CheckCollisionRecs(jugador.ObtenerZonaAtaque(), e->ObtenerHitbox())){
            e->RecibirDano(equipo.Golpear());
        }

        e->Pensar(mapa, casillaJugador);   // zombie: persigue. robot: patrulla (y persigue si te ve)
        e->Mover(dt);
        e->ActualizarAnimacion(dt);
        e->Atacar(jugador, dt);   // si esta pegado al jugador, le quita vida
    }
    //Inicializar el dibujo (siempre que se inicializa debe finalizarse también)
    // BeginDrawing();

    // //Limpia fondo a color negro
    // ClearBackground(BLACK);     
    // nivel.Dibujar(); // dibujamos el mapa (antes que al jugador, para que quede encima)
    // objetos.Dibujar(); // espadas en el piso y cofres

    // for(Enemigo *e : enemigos){
    //     e->Dibujar(); // dibujamos a los enemigos
    // }
    // jugador.Dibujar(); // dibujamos al jugador
    // DrawText(jugador.EstaAtacando() ? "ATACANDO" : "quieto", 10, 70, 20, YELLOW);
    // if (jugador.EstaAtacando()) DrawRectangleLinesEx(jugador.ObtenerZonaAtaque(), 2, RED);

    // //Imprimimos los FPS en la coordenada (10, 10)
    // DrawFPS(10, 10);
    // jugador.DibujarBarraVida(10, 42, 30, 16, 4);   // 5 barritas: se vacia una por cada golpe recibido
    // equipo.DibujarHUD(10, 98);                     // espada equipada, su durabilidad y avisos
    // objetos.DibujarInterfaz();                     // cuadricula del cofre (si esta abierto), encima de todo

    BeginDrawing();
    ClearBackground(BLACK);

    // TODO lo que pertenece al mundo del juego
    BeginMode2D(camara);

    nivel.Dibujar();
    objetos.Dibujar();

    for(Enemigo *e : enemigos){
        e->Dibujar();
    }

    jugador.Dibujar();

    // La zona de ataque también usa coordenadas del mundo
    if(jugador.EstaAtacando()){
        DrawRectangleLinesEx(jugador.ObtenerZonaAtaque(), 2, RED);
    }

    EndMode2D();

    // TODO lo que pertenece a la interfaz (coordenadas de pantalla)
    DrawText(jugador.EstaAtacando() ? "ATACANDO" : "quieto",
            10, 70, 20, YELLOW);

    DrawFPS(10, 10);
    jugador.DibujarBarraVida(10, 42, 30, 16, 4);
    equipo.DibujarHUD(10, 98);
    objetos.DibujarInterfaz();
}

bool Boton(Rectangle area, const char* texto){
    Vector2 mouse = GetMousePosition();// obtiene la posicion del mouse de x y y
    bool encima = CheckCollisionPointRec(mouse, area); // comprobar si algun punto está encima
    Color color = DARKGRAY;
    if(encima){
        color = GRAY;
    }
    DrawRectangleRec(area, color);
    DrawText(texto, area.x + 67, area.y + 13, 20, WHITE);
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