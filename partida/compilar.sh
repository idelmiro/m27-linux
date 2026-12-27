#!/bin/bash
# compilar.sh LINUX BUSYBOX ADBD SAIDA: kernel, módulos, ramdisk, seletor e as imagens das partições de partida.
#   LINUX    código do Linux 7.4 já com kernel/linux-7.4-m27.patch (ver docs/COMPILAR.md)
#   BUSYBOX  busybox estático para ARM
#   ADBD     adbd do Android 4.4 para ARM
set -euo pipefail; A=$(cd "$(dirname "$0")" && pwd); L=$(cd "$1" && pwd); B=$(realpath "$2"); D=$(realpath "$3"); mkdir -p "$4"; S=$(cd "$4" && pwd)
export ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- LOCALVERSION= KBUILD_BUILD_USER=m27 KBUILD_BUILD_HOST=linux
export KBUILD_BUILD_TIMESTAMP=${KBUILD_BUILD_TIMESTAMP:-2026-12-27} KBUILD_BUILD_VERSION=1
sh "$A/carregando/compilar.sh" "$L" "$A/carregando/fonte.ttf" "$S/m27carregando"
python3 "$A/initramfs/montar.py" "$B" "$S/m27carregando" "$D" "$L/raiz.cpio"
cp "$A/kernel/config" "$L/.config"; make -C "$L" olddefconfig </dev/null >/dev/null
make -C "$L" -j"$(nproc)" zImage modules rockchip/rk3188-sjgam-m27.dtb </dev/null
rm -rf "$S/lib"; make -C "$L" INSTALL_MOD_PATH="$S" INSTALL_MOD_STRIP=1 modules_install </dev/null >/dev/null
sh "$A/seletor/compilar.sh" "$S/seletor.bin"
python3 "$A/seletor/juntar.py" "$S/seletor.bin" "$L/arch/arm/boot/zImage" "$L/arch/arm/boot/dts/rockchip/rk3188-sjgam-m27.dtb" "$S"
