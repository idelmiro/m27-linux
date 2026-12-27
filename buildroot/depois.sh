#!/bin/sh
# Ajustes finais na raiz: tira o que o console não usa e o que escreveria na raiz só leitura.
T=$1; set -e
rm -rf "$T"/etc/init.d/S* "$T"/etc/init.d/rc? "$T"/usr/lib/udev/hwdb.d "$T"/etc/udev/hwdb.d "$T"/etc/udev/hwdb.bin "$T"/usr/share/alsa/ucm* "$T"/usr/share/man
ln -sfn /run "$T"/var/run; ln -sfn /tmp "$T"/var/log; ln -sfn /tmp "$T"/var/tmp; ln -sfn /proc/self/mounts "$T"/etc/mtab
mkdir -p "$T"/jogos "$T"/system/bin; ln -sfn /bin/sh "$T"/system/bin/sh   # o adbd de fábrica chama /system/bin/sh
