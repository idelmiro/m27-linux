#!/bin/sh
# compilar.sh LINUX FONTE.ttf SAIDA: usa a nolibc e os cabeçalhos do código do Linux
set -e; A=$(cd "$(dirname "$0")" && pwd); N=$1/tools/include/nolibc; T=$(mktemp -d)
python3 "$A/gerar.py" "$2" >"$T/letra.h"
arm-linux-gnueabihf-gcc -Os -Wall -mcpu=cortex-a9 -marm -static -nostdlib -fno-stack-protector -include "$N/nolibc.h" -I"$N" -I"$T" -idirafter "$1/include/uapi" -o "$3" "$A/m27carregando.c" -lgcc
arm-linux-gnueabihf-strip "$3"; rm -r "$T"
