#include <raylib.h> // Libreria para desarrollo de videojuegos
#include <iostream>
#include <string>
#include "nivel.h" // Nivel 1: mapa dibujado con las imagenes de assets/Mapa

// ######################## ESTADO DEL JUEGO EN VENTANAS ##############
enum EstadoJuego{
    MENU = 0,
    JUGANDO,
    PAUSA, 
    SALIDA
};


// ####################################################################

// #################### CLASE DE JUGADOR Y FUNCIONES ####################
class Jugador{ //Clase jugador
    private:
        Vector2 posicion;
        Vector2 origin;
        float velocidad;
        Texture2D caminar[8];
        Texture2D reposo;
        Rectangle source;
        Rectangle dest;
        int frameActual;
        float tiempoAnimacion;
        float duracionFrame;
        bool mirandoIzquierda;
        float factorCorrer;
        bool moviendose;
    public:
        Jugador(double, double, double);
        void CargarTexturas();
        void Mover( float);
        void ActualizarAnimacion(float);
        void Dibujar();
        void LiberarRecursos();
};

Jugador::Jugador(double x, double y, double velocidad){ // Constructor
    this->posicion.x = x;
    this->posicion.y = y;
    this->velocidad = velocidad;

    frameActual = 0;
    tiempoAnimacion = 0.0f;
    mirandoIzquierda = false;
    moviendose = false;
    duracionFrame = 0.10f;
    factorCorrer = 5.0f;

    source = {0.0f, 0.0f, 0.0f, 0.0f};
    dest = {0.0f, 0.0f, 65.0f, 65.0f};
    origin = {0.0f, 0.0f};

}

void Jugador::CargarTexturas(){// practicamente carga las imagenes
        reposo = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_behindBack.png");
        caminar[0] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk0.png");
        caminar[1] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk1.png");
        caminar[2] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk2.png");
        caminar[3] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk3.png");
        caminar[4] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk4.png");
        caminar[5] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk5.png");
        caminar[6] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk6.png");
        caminar[7] = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_walk7.png");
}
void Jugador::Mover(float dt){ // Detecta qué tecla esta presionando y que se está moviendo
        moviendose = false;
        mirandoIzquierda = false;
        float rapidez = velocidad;
        if (IsKeyDown(KEY_Q)) rapidez = velocidad * factorCorrer;
        //Si alguna tecla se presiona se mueve de coordenada(posicion)
        if (IsKeyDown(KEY_UP)){
            moviendose = true;
            posicion.y -= rapidez * dt;
        }
        if (IsKeyDown(KEY_DOWN)){
            posicion.y += rapidez * dt;
            moviendose = true;
        }
        if (IsKeyDown(KEY_LEFT)){
            moviendose = true;
            posicion.x -= rapidez * dt;
            mirandoIzquierda = true;
        }
        if (IsKeyDown(KEY_RIGHT)){
            moviendose = true;
            posicion.x += rapidez * dt;
        }

}

void Jugador::ActualizarAnimacion(float dt){// animacion de cuando camina a la izquierda o derecha
    source = {
        0,
        0,
        (float)caminar[frameActual].width,
        (float)caminar[frameActual].height
    };
    dest = {
        posicion.x,
        posicion.y,
        65.0f,
        65.0f
    };
    
    if(moviendose == true){
        origin = {0.0f, 0.0f};
        tiempoAnimacion += dt;
        if(mirandoIzquierda == true){
            source.width = -source.width;
        }
        if(tiempoAnimacion >= duracionFrame){
            frameActual = (frameActual + 1) % 8;
            tiempoAnimacion = 0.0f;
        }
    }else{
        frameActual = 0;
        tiempoAnimacion = 0.0f;
    }
}

void Jugador::Dibujar(){// dibuja dependiendo de si el jugador se está moviendo o no
    if(moviendose == true){
        DrawTexturePro(caminar[frameActual],source,  dest, origin, 0.0f, WHITE);
    }else{

        DrawTexturePro(reposo ,source,  dest, origin, 0.0f, WHITE);
    }

}

void Jugador::LiberarRecursos(){// es como un delete en punteros pero con las imagenes(texturas)
    UnloadTexture(caminar[0]);
    UnloadTexture(caminar[1]);
    UnloadTexture(caminar[2]);
    UnloadTexture(caminar[3]);
    UnloadTexture(caminar[4]);
    UnloadTexture(caminar[5]);
    UnloadTexture(caminar[6]);
    UnloadTexture(caminar[7]);
    UnloadTexture(reposo);
}
// ####################################################################################################
// ############################## FUNCIONES ##############################
bool Boton(Rectangle area, const char* texto);
void DibujarMenu(Texture2D fondo, EstadoJuego &estado);
Jugador jugando(Jugador jugador, float dt, Nivel &nivel);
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
                jugador = jugando(jugador, dt, nivel);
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
   // CloseWindow();// Cerramos la ventana (por que ya no esta abierta del while)
    return 0;
}

// #################################################################################
Jugador jugando(Jugador jugador, float dt, Nivel &nivel){
    jugador.Mover(dt);
    jugador.ActualizarAnimacion(dt);
    //Inicializar el dibujo (siempre que se inicializa debe finalizarse también)
    BeginDrawing();

    //Limpia fondo a color negro
    ClearBackground(BLACK);     
    nivel.Dibujar(); // dibujamos el mapa (antes que al jugador, para que quede encima)

    jugador.Dibujar(); // dibujamos al jugador

    //Imprimimos los FPS en la coordenada (10, 10)
    DrawFPS(10, 10);
    return jugador;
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