#!/bin/bash
# montar-sistema.sh BASE PROGRAMAS SAIDA.sqfs [nivel]: monta o m27-jogos.sqfs (como root ou com fakeroot).
#   BASE       raiz feita pelo Buildroot, ou um .sqfs já pronto do sistema
#   PROGRAMAS  pasta com o que foi compilado à parte: m27-launcher e, se mudaram, m27-rede, m27-capas, m27-cabo, m27-guarda, umtprd,
#              wpa_supplicant, wpa_cli, driver/ (vídeo do N64, Dreamcast e PSP), rede.html, capas/ (índice), lib/modules/ (módulos do kernel),
#              rtlwifi/ (firmware do Wi-Fi) e ca-certificates.crt. Com a raiz nova do Buildroot, todos são precisos
set -euo pipefail; A=$(cd "$(dirname "$0")/.." && pwd); T=$(mktemp -d); trap 'rm -rf "$T"' EXIT; S=$T/raiz; P=$2
if [ -d "$1" ]; then cp -a "$1" "$S"; else unsquashfs -n -q -d "$S" "$1" >/dev/null; fi
# os scripts e ajustes vêm todos do repositório: nada do .sqfs de partida fica para trás
rm -rf "$S/etc/m27" "$S/usr/share/m27/autoconfig"
for f in "$S"/usr/sbin/m27-*; do head -c 2 "$f" | grep -q '#!' && rm "$f"; done; rm -f "$S"/usr/sbin/m27-pastas
(cd "$A/sistema"; find . -type f) | while read -r f; do
	m=644; case $f in ./usr/sbin/m27-*) m=755 ;; esac; install -D -m $m "$A/sistema/$f" "$S/$f"
done
install -m755 "$P/m27-launcher" "$S/usr/bin/m27-launcher"
[ ! -f "$P/m27-capas" ] || install -m755 "$P/m27-capas" "$S/usr/bin/m27-capas"
for f in m27-rede m27-cabo m27-guarda umtprd wpa_supplicant wpa_cli; do [ ! -f "$P/$f" ] || install -m755 "$P/$f" "$S/usr/sbin/$f"; done
[ ! -d "$P/driver" ] || { rm -rf "$S/usr/lib/m27-driver"; install -d "$S/usr/lib/m27-driver"; install -m755 "$P"/driver/* "$S/usr/lib/m27-driver/"; }
[ ! -f "$P/rede.html" ] || install -m644 "$P/rede.html" "$S/usr/share/m27/rede.html"
[ ! -d "$P/capas" ] || { rm -rf "$S/usr/share/m27/capas"; install -d "$S/usr/share/m27/capas"; install -m644 "$P"/capas/* "$S/usr/share/m27/capas/"; }
[ ! -d "$P/rtlwifi" ] || { install -d "$S/usr/lib/firmware/rtlwifi"; install -m644 "$P"/rtlwifi/*.bin "$S/usr/lib/firmware/rtlwifi/"; }
[ ! -f "$P/ca-certificates.crt" ] || install -D -m644 "$P/ca-certificates.crt" "$S/etc/ssl/certs/ca-certificates.crt"
if [ -d "$P/lib/modules" ]; then
	rm -rf "$S/usr/lib/modules"; mkdir "$S/usr/lib/modules"; cp -r "$P"/lib/modules/* "$S/usr/lib/modules/"
	rm -f "$S"/usr/lib/modules/*/build "$S"/usr/lib/modules/*/source; chmod -R u=rwX,go=rX "$S/usr/lib/modules"
	for v in "$S"/usr/lib/modules/*; do depmod -b "$S/usr" "${v##*/}"; [ -s "$v/modules.dep" ]; done
fi
sh "$A/ferramentas/enxugar.sh" "$S"
if [ -n "${TESTE:-}" ]; then "$TESTE" "$S"; fi   # o ensaio no emulador põe aqui o que só ele usa
rm -f "$3"; mksquashfs "$S" "$3" -all-root -comp zstd -Xcompression-level "${4:-19}" -b 131072 -noappend -quiet -no-progress
ls -l "$3"; sha256sum "$3"
