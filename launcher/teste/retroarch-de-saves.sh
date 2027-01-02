#!/bin/sh
# RetroArch de mentira para testar_saves.py e testar_protecao.py. $ROTEIRO/fazer diz o que o "jogador" faz: "salvar" cria um espaço
# novo, "esperar" fica aberto até pedirem para fechar, "cair" morre sem gravar, "metade" morre no meio da gravação, "arquivo" grava
# o que está em $ROTEIRO/saida.bin, "travar" ignora o pedido, "nada" só sai. O automático segue o launcher.cfg, e um segundo pedido de fechar sai sem gravar, como no RetroArch.
for a in "$@"; do rom=$a; case $a in *launcher.cfg) cfg=${a##*|} ;; esac; done
d=$(dirname "$rom"); b=$M27_JOGOS/estados/${d##*/}/$(basename "${rom%.*}").state
op() { sed -n "s/^$1 = \"\(.*\)\"/\1/p" "$cfg"; }
poe() { printf 'RASTATE\001MEM \020\000\000\000%-16.16sEND \000\000\000\000' "$1"; }
tira() { dd if="$1" bs=16 skip=1 count=1 2>/dev/null | sed 's/ *$//'; }
carregou=nada; [ "$(op savestate_auto_load)" = true ] && [ -f "$b.auto" ] && carregou=$(tira "$b.auto")
read -r f <"$ROTEIRO/fazer"
p=0; trap 'p=$((p+1)); echo pedido >>"$ROTEIRO/pedidos"; [ $p -lt 2 ] || exit 1' TERM
echo "$carregou" >"$ROTEIRO/carregou"
case $f in *salvar*) n=$(ls "$b"* | sed -n 's/.*\.state\([0-9]*\)$/\1/p' | sort -n | tail -1); n=$((${n:-0} + 1)); poe "espaco $n" >"$b$n"; echo foto >"$b$n.png" ;; esac
case $f in
*esperar*) while [ $p = 0 ]; do sleep 0.1; done; sleep 0.6 ;;   # o tempo de gravar
sozinho*) sleep ${f#sozinho } ;;   # sai sem ninguém pedir, como pelo menu do RetroArch ou por um controle externo
combo*) n=${f#combo}; while [ ! -e "$ROTEIRO/combo" ]; do sleep 0.1; done; sleep ${n:-0} ;;   # SELECT + START: o RetroArch sai por conta própria
devagar*) while [ $p = 0 ]; do sleep 0.1; done; sleep ${f#devagar } ;;
grava-fica*) sleep ${f#grava-fica }; poe "saida $f" >"$b.auto"; while :; do sleep 0.2; done ;;   # gravou tudo e ainda não saiu
some) exit 0 ;;
*travar*) trap '' TERM; while :; do sleep 0.2; done ;;
*cair*) sleep 5.5; kill -SEGV $$ ;;
*arquivo*) sleep 0.5; cp "$ROTEIRO/saida.bin" "$b.auto"; exit 0 ;;   # uma gravação comprimida pronta, e saída normal
*metade*) sleep 5.5; poe "saida $f" | head -c 24 >"$b.auto"; kill -SEGV $$ ;;
esac
sleep 0.5; [ "$(op savestate_auto_save)" = true ] && { poe "saida $f" >"$b.auto"; echo foto >"$b.auto.png"; }
exit 0
