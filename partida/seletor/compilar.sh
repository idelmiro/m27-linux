#!/bin/sh
# compilar.sh SAIDA.bin
set -e; A=$(cd "$(dirname "$0")" && pwd)
arm-linux-gnueabihf-gcc -march=armv7-a+fp -nostdlib -static -Wl,--build-id=none -Wl,-Ttext=0 -x assembler-with-cpp "$A/seletor.S" -o "$1.elf"
arm-linux-gnueabihf-objcopy -O binary -j .text "$1.elf" "$1"; rm "$1.elf"
