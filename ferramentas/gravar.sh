#!/bin/bash
# Grava o M27 Linux num cartão NOVO. APAGA TUDO nele. Nunca use com o cartão original do console.
#   sudo bash gravar.sh IMAGEM.img[.gz] /dev/sdX --conferir    só confere, não grava
#   sudo bash gravar.sh IMAGEM.img[.gz] /dev/sdX               grava e lê de volta
set -euo pipefail
falha() { echo "PAROU: $*" >&2; exit 1; }
IMG=${1:-}; D=${2:-}
[ -f "$IMG" ] || falha "diga a imagem e o cartão, por exemplo: gravar.sh m27-linux-2.0.img.gz /dev/sdc"
[ "$(id -u)" = 0 ] || falha "rode com sudo."
[ -b "$D" ] && [ "$(lsblk -dno TYPE "$D")" = disk ] || falha "diga o cartão inteiro, por exemplo /dev/sdc. Veja a lista com: lsblk -o NAME,SIZE,TRAN,MODEL"
N=$(cat "/sys/block/$(basename "$D")/size")
case $D in /dev/mmcblk*) ;; *) [ "$(lsblk -dno TRAN "$D")" = usb ] && [ "$(lsblk -dno RM "$D" | tr -d ' ')" = 1 ] || falha "$D não é um cartão em leitor USB.";; esac
[ "$N" != 30720000 ] || falha "$D tem o tamanho exato do cartão original do console."
[ "$N" -gt 7000000 ] && [ "$N" -lt 1100000000 ] || falha "$D tem $((N / 1953125)) GB; use um cartão de 4 a 512 GB."
! lsblk -no MOUNTPOINTS "$D" | grep -q '[^[:space:]]' || falha "o cartão está aberto; desmonte-o no gerenciador de arquivos, sem tirar do leitor."
SOMAS=$(dirname "$IMG")/SHA256SUMS
if [ -f "$SOMAS" ]; then
	echo "Conferindo a imagem..."; E=$(awk -v n="$(basename "$IMG")" '$2 == n {print $1}' "$SOMAS")
	[ -n "$E" ] && [ "$(sha256sum <"$IMG" | cut -c1-64)" = "$E" ] || falha "a imagem não confere com SHA256SUMS."
fi
le() { case $IMG in *.gz) gzip -dc "$IMG" ;; *) cat "$IMG" ;; esac; }
echo; lsblk -o NAME,SIZE,FSTYPE,LABEL,MODEL "$D"; echo
[ "${3:-}" != --conferir ] || { echo "Tudo certo para gravar em $D. Nada foi gravado."; exit 0; }
read -rp "Isto APAGA TUDO em $D. Digite APAGAR para continuar: " R; [ "$R" = APAGAR ] || falha "cancelado; nada foi gravado."
T=$(le | wc -c); H=$(le | sha256sum | cut -c1-64)
[ "$T" -gt 0 ] || falha "não consegui ler a imagem."
echo "1/2 gravando"; le | dd of="$D" bs=4M iflag=fullblock conv=fsync status=progress
dd if=/dev/zero of="$D" bs=512 seek=$((N - 33)) count=33 conv=fsync status=none   # cópia de tabela GPT antiga
blockdev --flushbufs "$D"
echo "2/2 lendo de volta"; [ "$(dd if="$D" bs=4M iflag=direct,count_bytes count="$T" status=progress | sha256sum | cut -c1-64)" = "$H" ] || falha "a leitura não bate; não use este cartão."
sync; echo "PRONTO: gravado e conferido em $D. Ponha o cartão no console e ligue: ele pergunta o idioma e cria a área de jogos."
