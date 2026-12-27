#!/bin/sh
# Refaz as SDL2 estáticas de sdl/pc e sdl/arm. Uso: compilar-sdl.sh pc|arm PASTA_DO_FONTE_DA_SDL
# Fonte: git clone --depth 1 -b release-2.32.10 https://github.com/libsdl-org/SDL
# Para arm, no Ubuntu/Debian: g++-arm-linux-gnueabihf e, na arquitetura armhf,
# libdrm-dev libgbm-dev libegl-dev libgles-dev libudev-dev (libudev-dev só de cabeçalho; carrega na hora).
set -e
ALVO=$1; FONTE=$(cd "$2" && pwd); AQUI=$(cd "$(dirname "$0")" && pwd); B=$(mktemp -d)
O="-DCMAKE_BUILD_TYPE=Release -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST=OFF -DSDL_X11=OFF -DSDL_WAYLAND=OFF -DSDL_OPENGL=OFF -DSDL_AUDIO=OFF -DSDL_HAPTIC=OFF -DSDL_HIDAPI=OFF -DSDL_SENSOR=OFF -DSDL_VULKAN=OFF -DSDL_DBUS=OFF -DSDL_IBUS=OFF"
if [ "$ALVO" = pc ]; then O="$O -DSDL_KMSDRM=OFF -DSDL_LIBUDEV=OFF"; fi
if [ "$ALVO" = arm ]; then O="$O -DCMAKE_TOOLCHAIN_FILE=$AQUI/../arm.cmake -DSDL_KMSDRM=ON"; fi
cmake -S "$FONTE" -B "$B" $O -DCMAKE_INSTALL_PREFIX="${SAIDA:-$AQUI/$ALVO}"
cmake --build "$B" -j"$(nproc)"
cmake --install "$B"
