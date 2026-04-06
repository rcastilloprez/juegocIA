#!/bin/bash

clear

echo -e "\033[38;5;51m\033[1m"
cat << "LOGO"
╔══════════════════════════════════════════════════════════════════════╗
║                                                                      ║
║        ██████╗ ██╗   ██╗███╗   ██╗ ██████╗ ███████╗ ██████╗        ║
║        ██╔══██╗██║   ██║████╗  ██║██╔════╝ ██╔════╝██╔═══██╗       ║
║        ██║  ██║██║   ██║██╔██╗ ██║██║  ███╗█████╗  ██║   ██║       ║
║        ██║  ██║██║   ██║██║╚██╗██║██║   ██║██╔══╝  ██║   ██║       ║
║        ██████╔╝╚██████╔╝██║ ╚████║╚██████╔╝███████╗╚██████╔╝       ║
║        ╚═════╝  ╚═════╝ ╚═╝  ╚═══╝ ╚═════╝ ╚══════╝ ╚═════╝        ║
║                                                                      ║
║              ██████╗ ██╗   ██╗███████╗███████╗████████╗             ║
║             ██╔═══██╗██║   ██║██╔════╝██╔════╝╚══██╔══╝             ║
║             ██║   ██║██║   ██║█████╗  ███████╗   ██║                ║
║             ██║▄▄ ██║██║   ██║██╔══╝  ╚════██║   ██║                ║
║             ╚██████╔╝╚██████╔╝███████╗███████║   ██║                ║
║              ╚══▀▀═╝  ╚═════╝ ╚══════╝╚══════╝   ╚═╝                ║
║                                                                      ║
║                   ⚔  3D OPENGL EDITION  ⚔                           ║
║                                                                      ║
║                 🎮 MOTOR GRÁFICO 3D REAL EN C 🎮                    ║
║                                                                      ║
╚══════════════════════════════════════════════════════════════════════╝
LOGO
echo -e "\033[0m"

echo -e "\033[38;5;226m"
echo "╔═══════════════════════════════════════════════════════════════╗"
echo "║                   CARACTERÍSTICAS TÉCNICAS:                   ║"
echo "╠═══════════════════════════════════════════════════════════════╣"
echo "║  • Motor 3D completo con OpenGL + GLX + X11                   ║"
echo "║  • Resolución nativa: 1366x768 (pantalla completa adaptable)  ║"
echo "║  • Texturas procedurales generadas en tiempo real             ║"
echo "║  • Sistema de iluminación dinámica con múltiples luces        ║"
echo "║  • Niebla volumétrica con atenuación exponencial              ║"
echo "║  • Sistema de partículas avanzado (1000 partículas max)       ║"
echo "║  • Enemigos con animación, IA y billboard rendering           ║"
echo "║  • Sombras proyectadas en tiempo real                         ║"
echo "║  • Efectos especiales: muzzle flash, explosiones, trails      ║"
echo "║  • HUD con minimapa, barras de vida, crosshair                ║"
echo "║  • Física simple con gravedad y colisiones                    ║"
echo "║  • Mapas procedurales de 32x32 tiles                          ║"
echo "║  • 20 enemigos simultáneos, 50 proyectiles activos            ║"
echo "║  • Renderizado a ~60 FPS                                      ║"
echo "╚═══════════════════════════════════════════════════════════════╝"
echo -e "\033[0m"

echo -e "\033[38;5;46m"
echo "                    ╔══════════════════════════════╗"
echo "                    ║         CONTROLES:           ║"
echo "                    ╠══════════════════════════════╣"
echo "                    ║  WASD      - Moverse         ║"
echo "                    ║  Mouse     - Mirar alrededor ║"
echo "                    ║  SPACE     - Disparar        ║"
echo "                    ║  ESC       - Salir           ║"
echo "                    ╚══════════════════════════════╝"
echo -e "\033[0m"

if [ ! -f "dungeon_quest_gl" ]; then
    echo -e "\n\033[38;5;196mCompilando motor OpenGL...\033[0m"
    make
    if [ $? -ne 0 ]; then
        echo -e "\033[38;5;196mError en compilación\033[0m"
        exit 1
    fi
fi

echo -e "\n\033[38;5;51m🎮 Iniciando motor 3D OpenGL...\033[0m\n"
sleep 1

./dungeon_quest_gl

echo -e "\n\033[38;5;226m╔═══════════════════════════════════════════════╗"
echo "║     ¡Gracias por jugar DUNGEON QUEST 3D!      ║"
echo "╚═══════════════════════════════════════════════╝\033[0m\n"
