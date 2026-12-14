# Iron-Labyrinth
El jugador controla a un aventurero que debe explorar una mazmorra formada por habitaciones y pasillos interconectados. Durante su exploración encontrará enemigos, objetos, obstáculos y puertas bloqueadas. Su objetivo será localizar los elementos necesarios para escapar.
## Requisitos
- Windows con MSYS2 (UCRT64), g++ y raylib
## Compilar y ejecutar
- cd .\Inicializacion-main\
g++ main.cpp enemigo.cpp robot.cpp bfs.cpp src/items/Item.cpp src/items/Pocion.cpp -o main.exe -lraylib -lopengl32 -lgdi32 -lwinmm
.\main.exe
## Controles
| Tecla | Acción |
| --- | --- |
| Flechas | Moverse |
| Q | Correr |
| W | Atacar |
| E | Recoger o abrir |
| R | Usar poción de curación |
| T | Usar poción de resistencia |
| P | Inventario |
| H | Ayuda |
