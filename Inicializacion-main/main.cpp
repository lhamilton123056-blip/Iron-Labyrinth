#include <raylib.h> // Libreria para desarrollo de videojuegos
#include <iostream>
#include <string>
#include <vector>
#include "nivel.h" // Nivel 1: mapa dibujado con las imagenes de assets/Mapa
#include "player.h"
#include "enemigo.h"      // Enemigo (hereda de Personaje) y BFS
#include "robot.h"         // Robot: otro tipo de enemigo (patrulla)
#include "conversion.h"   // de pixeles a casillas del mapa

// ######################## ESTADO DEL JUEGO EN VENTANAS ##############
enum EstadoJuego{
    MENU = 0,
    JUGANDO,
    PAUSA, 
    SALIDA
};


// ####################################################################
bool Boton(Rectangle area, const char* texto);
void DibujarMenu(Texture2D fondo, EstadoJuego &estado);
void jugando(Jugador &jugador, std::vector<Enemigo*> &enemigos, const Mapa &mapa, float dt, Nivel &nivel);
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

    // El nivel como matriz de 0 y 1, para que el BFS calcule rutas
    Mapa mapa = nivel.ComoMatriz();

<<<<<<< Updated upstream
    // Creamos un zombie en cada casilla marcada con E en el dibujo del nivel
    std::vector<Enemigo> enemigos;
    for(Vector2 aparicion : nivel.Enemigos()){
       enemigos.push_back(Enemigo(aparicion.x, aparicion.y, 90.0f, 12)); 
=======
        // Lista de enemigos: permite almacenar zombies y robots mediante polimorfismo.
    std::vector<Enemigo*> enemigos;

    for(Vector2 aparicion : nivel.Enemigos()){
        enemigos.push_back(new Enemigo(aparicion.x, aparicion.y, 90.0f, 12));
    }
>>>>>>> Stashed changes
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
 
    while (!WindowShouldClose()){//Mientras que la ventana no se cierre 
        float dt = GetFrameTime();// obtiene el tiempo de cada frame, 
            //util para las animaciones, normalmente se calcula en segundos
        switch(estadoActual){
            case MENU:
                DibujarMenu(fondo, estadoActual);
                if(estadoActual == JUGANDO){ // se presiono JUGAR: ajustamos la ventana al nivel
                    SetWindowSize(nivel.Ancho(), nivel.Alto());
                }
                break;
            case JUGANDO:
                jugando(jugador, enemigos, mapa, dt, nivel);
            break;
            case SALIDA:
                CloseWindow();
            break;
        }
        //Finalizamos el dibujo
        EndDrawing();

    }
    UnloadTexture(fondo);
    nivel.LiberarRecursos();// liberamos las texturas del nivel
    jugador.LiberarRecursos();// liberamos las texturas del jugador
    for(Enemigo *e : enemigos){
        e->LiberarRecursos();// liberamos las texturas de los enemigos
        delete e;            // y los destruimos (los creamos con new)
    }
   // CloseWindow();// Cerramos la ventana (por que ya no esta abierta del while)
    return 0;
}

// #################################################################################
void jugando(Jugador &jugador, std::vector<Enemigo*> &enemigos, const Mapa &mapa, float dt, Nivel &nivel){
    jugador.Mover(dt);
    jugador.Chocar(nivel);
    jugador.ActualizarAnimacion(dt);

    // Los enemigos piensan segun su tipo: casilla del jugador -> ruta del BFS -> caminar
    Vector2 centro = jugador.ObtenerCentro();
    Casilla casillaJugador = PixelACasilla(centro.x, centro.y);
    for(Enemigo *e : enemigos){
        if(!e->EstaVivo()) continue;   // los enemigos muertos ya no hacen nada

        // Si el jugador esta atacando y su golpe toca al enemigo, le quita 1 de vida
        if(jugador.EstaAtacando() && CheckCollisionRecs(jugador.ObtenerZonaAtaque(), e->ObtenerHitbox())){
            e->RecibirDano(1);
        }

        e->Pensar(mapa, casillaJugador);   // zombie: persigue. robot: patrulla (y persigue si te ve)
        e->Mover(dt);
        e->ActualizarAnimacion(dt);
        e->Atacar(jugador, dt);   // si esta pegado al jugador, le quita vida
    }
    //Inicializar el dibujo (siempre que se inicializa debe finalizarse también)
    BeginDrawing();

    //Limpia fondo a color negro
    ClearBackground(BLACK);     
    nivel.Dibujar(); // dibujamos el mapa (antes que al jugador, para que quede encima)

    for(Enemigo *e : enemigos){
        e->Dibujar(); // dibujamos a los enemigos
    }
    jugador.Dibujar(); // dibujamos al jugador
    DrawText(jugador.EstaAtacando() ? "ATACANDO" : "quieto", 10, 70, 20, YELLOW);
    if (jugador.EstaAtacando()) DrawRectangleLinesEx(jugador.ObtenerZonaAtaque(), 2, RED);

    //Imprimimos los FPS en la coordenada (10, 10)
    DrawFPS(10, 10);
    jugador.DibujarBarraVida(10, 42, 30, 16, 4);   // 5 barritas: se vacia una por cada golpe recibido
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