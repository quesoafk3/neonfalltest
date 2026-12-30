# NEON FALL - Entrega 8

## Preparar (Ubuntu 24.04, también en WSL2)
    sudo apt install pacman-package-manager makepkg libarchive-tools build-essential cmake git curl pkg-config libsdl2-dev

Añade al final de /etc/pacman.conf (es la configuración que indica PacBrew; no verifica firmas):

    [pacbrew]
    SigLevel = Optional TrustAll
    Server = http://pacbrew.mydedibox.fr/packages/

Después:

    sudo pacman -Sy
    sudo pacman -S ps4-openorbis ps4-openorbis-portlibs

## Probar en PC
    cmake -S . -B build-pc && cmake --build build-pc && ./build-pc/neonfall
WASD: mover. Flechas: cámara. Espacio: saltar. C: agacharse. Shift: correr. E: usar. F: disparar. Q: curarse. Esc: pausa. Menús: flechas y Espacio.

## Compilar el PKG
    ./build_ps4.sh

## En la PS4
La primera vez aparecen los números 1 a 7. Pulsa el botón para: 1 saltar (X), 2 agacharse (círculo), 3 correr (L1), 4 usar (cuadrado), 5 disparar (R1), 6 curarse (triángulo), 7 pausa (Options).
Stick izquierdo: mover. Stick derecho: cámara (si no responde bien, avísame).
Para reasignar, borra /data/neonfall/controls.bin. Registro: /data/neonfall/log.txt

Partida nueva: borra /data/neonfall/save.bin (en PC, neonfall_data/save.bin).
