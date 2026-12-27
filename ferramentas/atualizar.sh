#!/bin/bash
# atualizar.sh PASTA: leva um cartão que já tem o M27 Linux 1.6 a 1.9 para esta versão, pelo cabo USB, com o console ligado.
# Jogos, saves e ajustes ficam. PASTA tem kernel.img, boot.img, recovery.img e m27-jogos-VERSAO.sqfs.
# O sistema em uso fica guardado como m27-jogos-anterior.sqfs; os mais velhos, na partição do sistema, são apagados.
set -euo pipefail; cd "$1"; A=${ADB:-adb}; export ANDROID_SERIAL=${ANDROID_SERIAL:-M27ATUAL}
falha() { echo "PAROU: $*" >&2; exit 1; }
s() { timeout 180 $A shell "$@" </dev/null 2>&1 | tr -d '\r'; }
sha() { sha256sum <"$1" | cut -c1-64; }
Q=$(ls m27-jogos-*.sqfs); [ -f "$Q" ] || falha "quero um só m27-jogos-VERSAO.sqfs na pasta."
[ "$($A get-state 2>/dev/null)" = device ] || falha "o console não está ligado no cabo."
[ "$(s '[ -f /run/m27/sistema/.m27-sistema ] && grep -q PARTNAME=kernel /sys/class/block/mmcblk0p2/uevent && grep -q PARTNAME=boot /sys/class/block/mmcblk0p3/uevent && grep -q PARTNAME=recovery /sys/class/block/mmcblk0p4/uevent && echo sim')" = sim ] || falha "este cartão não está no formato das versões 1.6 a 1.9. Grave a imagem completa."
[ -z "$(s 'pidof retroarch')" ] || falha "há um jogo aberto."
V=${Q#m27-jogos-}; echo "Versão no console: $(s 'cat /etc/m27/versao'). Nova: ${V%.sqfs}"
[ "${SIM:-}" = 1 ] || { read -rp "Digite ATUALIZAR para continuar: " R; [ "$R" = ATUALIZAR ] || falha "cancelado; nada mudou."; }
# 1. o sistema novo entra ao lado do atual; os guardados saem antes, para haver espaço
s 'mount -o remount,rw /run/m27/sistema; cd /run/m27/sistema; rm -f m27-jogos-*.sqfs novo.sqfs'
trap 's "cd /; sync; mount -o remount,ro /run/m27/sistema"' EXIT
$A push "$Q" /run/m27/sistema/novo.sqfs >/dev/null
[ "$(s 'sync; echo 3 >/proc/sys/vm/drop_caches; sha256sum </run/m27/sistema/novo.sqfs | cut -c1-64')" = "$(sha "$Q")" ] || falha "a cópia do sistema veio com erro; nada mudou."
# 2. a partida: o kernel novo abre também o sistema antigo, então uma queda de energia aqui não deixa o console sem nenhum
for x in kernel:2 boot:3 recovery:4; do
	n=${x%:*}.img; p=/dev/mmcblk0p${x#*:}; $A push "$n" /tmp/parte.img >/dev/null
	[ "$(s 'sha256sum </tmp/parte.img | cut -c1-64')" = "$(sha "$n")" ] || falha "a cópia de $n veio com erro."
	s "dd if=/tmp/parte.img of=$p bs=64k conv=fsync,notrunc 2>/dev/null; sync; echo 3 >/proc/sys/vm/drop_caches; rm /tmp/parte.img" >/dev/null
	[ "$(s "head -c $(stat -c %s "$n") $p | sha256sum | cut -c1-64")" = "$(sha "$n")" ] || falha "$n NÃO ficou bem gravado. Não desligue o console e rode de novo."
	echo "$n gravado e conferido"
done
# 3. a troca, sem um instante em que falte o arquivo
[ "$(s 'cd /run/m27/sistema && ln m27-jogos.sqfs m27-jogos-anterior.sqfs && mv -f novo.sqfs m27-jogos.sqfs && sync && echo sim')" = sim ] || falha "não consegui trocar o sistema; o anterior continua valendo."
echo "PRONTO. Reinicie o console pelo menu (START, Desligar, Reiniciar)."
