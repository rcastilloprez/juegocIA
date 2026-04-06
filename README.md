# DUNGEON QUEST 3D

Juego FPS en **C puro** con **OpenGL + GLX + X11**.

## Requisitos
- Linux con X11
- `gcc`
- `libGL`
- `libX11`
- `libm`

## Compilar
```bash
make clean && make
```

## Ejecutar
```bash
./play_gl.sh
```

## Controles
- `W A S D`: mover
- `Mouse`: mirar
- `ESPACIO`: disparar
- `ESC`: salir

## Características actuales
- Motor 3D real (OpenGL fixed pipeline)
- Menú principal 3D
- Enemigos con modelos 3D por tipo y animaciones
- IA con persecución/orbita/ataque cercano y a distancia
- Proyectiles jugador/enemigos
- Sistema de partículas y glow
- Wave system con escalado de dificultad
- HUD: vida, munición, FPS, wave, crosshair dinámico
- Ítems (vida, munición, score)
