#!/bin/sh
# enxugar.sh RAIZ: tira da raiz feita pelo Buildroot o que o console não usa.
set -eu; cd "$1"; [ -d usr/lib/libretro ] && [ -d etc/m27 ] || { echo "isto nao e a raiz do M27: $1" >&2; exit 1; }
soltos() { find . -type l ! -exec test -e {} \; -print | sort; }   # atalhos sem destino
antes=$(soltos)
# programas de teste e de conserto que nada chama
(cd usr/bin; rm -f m27menu m27tecla m27esticar modetest modeprint proptest vbltest drmdevice compile_et mk_cmds aserver alsamixer arecord chattr lsattr)
(cd usr/sbin; rm -f e4crypt e2undo badblocks mke2fs mkfs.ext* tune2fs dumpe2fs e2freefrag logsave mklost+found filefrag e2fsck fsck fsck.ext* tune.exfat dump.exfat exfatlabel exfat2img)
# bibliotecas que só eles usavam
(cd usr/lib; rm -f libext2fs.so* libe2p.so* libcom_err.so* libss.so* libuuid.so* libncurses.so* libform.so* libmenu.so* libpanel.so* libatopology.so* libstdc++.so.*-gdb.py libgcc_s.so)
rm -rf usr/share/et usr/share/ss usr/share/terminfo var/www etc/cron etc/init.d
# emulador que nenhum sistema da lista usa
rm -f usr/lib/libretro/snes9x2010_libretro.so
# regras do udev de aparelhos que o console não tem
(cd usr/lib/udev; rm -f cdrom_id collect dmi_memory_id fido_id mtd_probe v4l_id
cd rules.d; rm -f 60-cdrom_id.rules 60-dmi-id.rules 60-fido-id.rules 60-gpiochip.rules 60-infiniband.rules 60-persistent-media-controller.rules 60-persistent-storage-mtd.rules 60-persistent-storage-tape.rules 60-persistent-v4l.rules 64-btrfs.rules 70-camera.rules 70-memory.rules 75-probe_mtd.rules)
# fusos horários: fica o do sistema
f=$(readlink etc/localtime); f=${f#../usr/share/zoneinfo/}; mkdir -p usr/share/fuso/"$(dirname "$f")"; cp -L usr/share/zoneinfo/"$f" usr/share/fuso/"$f"; rm -rf usr/share/zoneinfo; mv usr/share/fuso usr/share/zoneinfo
# os atalhos que perderam o destino agora
soltos | while read -r l; do echo "$antes" | grep -qxF "$l" || rm "$l"; done
