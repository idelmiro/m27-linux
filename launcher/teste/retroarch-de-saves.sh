#!/bin/sh
# RetroArch de mentira para testar_saves.py. $ROTEIRO/fazer diz o que o "jogador" faz: "salvar" cria um espaço novo,
# "esperar" fica aberto até ser morto, "nada" só sai. O automático segue o launcher.cfg, como no RetroArch.
for a in "$@"; do rom=$a; case $a in *launcher.cfg) cfg=${a##*|} ;; esac; done
d=$(dirname "$rom"); b=$M27_JOGOS/estados/${d##*/}/$(basename "${rom%.*}").state
op() { sed -n "s/^$1 = \"\(.*\)\"/\1/p" "$cfg"; }
carregou=nada; [ "$(op savestate_auto_load)" = true ] && [ -f "$b.auto" ] && carregou=$(cat "$b.auto")
echo "$carregou" >"$ROTEIRO/carregou"
read -r f <"$ROTEIRO/fazer"
case $f in *salvar*) n=$(ls "$b"* | sed -n 's/.*\.state\([0-9]*\)$/\1/p' | sort -n | tail -1); n=$((${n:-0} + 1)); echo "espaco $n" >"$b$n"; echo foto >"$b$n.png" ;; esac
case $f in *esperar*) exec sleep 60 ;; esac
sleep 0.5; [ "$(op savestate_auto_save)" = true ] && { echo "saida $f" >"$b.auto"; echo foto >"$b.auto.png"; }
exit 0
