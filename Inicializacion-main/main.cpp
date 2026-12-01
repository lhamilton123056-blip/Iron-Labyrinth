#include <raylib.h> // Libreria para desarrollo de videojuegos
#include <iostream>
#include <string>

//Inicializamos anchura y altura del jugador como constante para que no cambie
const auto JUGADOR_anchura = 32.0f;
const auto JUGADOR_altura = 32.0f;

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

    source = {0.0f, 0.0f, 0.0f, 0.0f};
    dest = {0.0f, 0.0f, 0.0f, 0.0f};
    origin = {0.0f, 0.0f};

}

void Jugador::CargarTexturas(){// practicamente carga las imagenes
        reposo = LoadTexture("assets/Jugadores/Protagonista1/character_malePerson_wide.png");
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
        //Si alguna tecla se presiona se mueve de coordenada(posicion)
        if (IsKeyDown(KEY_UP)){
            moviendose = true;
            posicion.y -= velocidad * dt;
        }
        if (IsKeyDown(KEY_DOWN)){
            posicion.y += velocidad * dt;
            moviendose = true;
        }
        if (IsKeyDown(KEY_LEFT)){
            moviendose = true;
            posicion.x -= velocidad * dt;
            mirandoIzquierda = true;
        }
        if (IsKeyDown(KEY_RIGHT)){
            moviendose = true;
            posicion.x += velocidad * dt;
        }

}

void Jugador::ActualizarAnimacion(float dt){// animacion de cuando camina a la izquierda o derecha
    if(moviendose == true){
        source = {
            0,
            0,
            (float)caminar[frameActual].width,
            (float)caminar[frameActual].height
        };
        dest = {
            posicion.x,
            posicion.y,
            (float)caminar[frameActual].width,
            (float)caminar[frameActual].height
        };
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
        DrawTexture(reposo, posicion.x, posicion.y, WHITE);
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

// ##################################     MAIN     ################################# 
int main(){
    //Dimensiones de la ventana
    auto ventana_anchura = 1200;
    auto ventana_altura = 700;

    //Titulo de la ventana
    std::string titulo = "Iron-Labyrinth";

    //Inicializar la ventana
    InitWindow(ventana_anchura, ventana_altura, titulo.c_str());
    
    //Usar 60 FPS 
    SetTargetFPS(60);
    
    //Inicializamos posiciones y creamos al jugador
    auto x = ventana_anchura / 2.0f;
    auto y = ventana_altura / 2.0f;
    Jugador jugador(x, y, 200.0f);// el tercer argumento es la velocidad
    jugador.CargarTexturas(); // cargamos las texturas del jugador
 
    
    while (!WindowShouldClose()){//Mientras que la ventana no se cierre 
        float dt = GetFrameTime();// obtiene el tiempo de cada frame, 
            //util para las animaciones, normalmente se calcula en segundos

        jugador.Mover(dt);
        jugador.ActualizarAnimacion(dt);



        //Inicializar el dibujo (siempre que se inicializa debe finalizarse también)
        BeginDrawing();
 
       //Limpia fondo a color negro
        ClearBackground(BLACK);        

        jugador.Dibujar(); // dibujamos al jugador

        //Imprimimos los FPS en la coordenada (10, 10)
        DrawFPS(10, 10);

        //Imprime en dónde se inicializa el jugador (coordenadas)
        DrawText("Empieza en:", 10, 40, 20, YELLOW);

        //Finalizamos el dibujo
        EndDrawing();
    }
    jugador.LiberarRecursos();// liberamos las texturas del jugador
    CloseWindow();// Cerramos la ventana (por que ya no esta abierta del while)
    return 0;
}

// #################################################################################
