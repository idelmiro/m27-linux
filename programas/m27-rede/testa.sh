# testa.sh PROGRAMA PORTA PAGINA: pedidos de verdade contra uma pasta de mentira
P=$1; N=$2; J=/tmp/jj$N; U=http://127.0.0.1:$N; rm -rf $J; mkdir -p $J/snes/imagens $J/psx $J/.m27/recebendo; echo segredo >$J/.m27/wifi.conf; echo sis >$J/m27-jogos.sqfs; echo velho >$J/.m27/recebendo/123; ln -s /etc $J/psx/etc
exec 9>&1; $P $J $N /tmp/est$N ${3:?pagina} & S=$!; sleep .7
f=0; ok(){ if [ "$2" = "$3" ]; then echo "ok  $1"; else echo "FALHA $1: veio [$2], esperado [$3]"; f=$((f+1)); fi; }
c(){ curl -s -m 60 -o /tmp/o$N -w '%{http_code}' --path-as-is "$@"; }
ok sobra "$(ls $J/.m27/recebendo)" ""
ok pagina "$(c $U/)" 200
ok lista "$(curl -s "$U/?lista" | python3 -c 'import json,sys;print(sorted(i["nome"] for i in json.load(sys.stdin)["itens"]))')" "['psx', 'snes']"
for x in /.m27/wifi.conf /%2em27/wifi.conf /snes/../.m27/wifi.conf /snes/%2e%2e/.m27/wifi.conf /snes/..%2f.m27/wifi.conf //.m27/wifi.conf /snes/./../.m27/wifi.conf /m27-jogos.sqfs /M27-JOGOS.SQFS /snes/%00 /snes/..; do r=$(c "$U$x"); case $r in 400|404) r=nao;; esac; ok "escondido $x" $r nao; grep -q 'segredo\|^sis' /tmp/o$N && { echo VAZOU; f=$((f+1)); }; done
ok "destino escondido" "$(c -X MOVE -H "Destination: $U/.m27/x/y" $U/snes/imagens)" 403
ok "put escondido" "$(c -T /etc/hostname $U/snes/.oculto)" 403
ok "propfind escondido" "$(c -X PROPFIND $U/.m27)" 404
[ -s /tmp/g200 ] || head -c 200000000 /dev/urandom >/tmp/g200
ok "put grande" "$(c -T /tmp/g200 "$U/snes/A%C3%A7%C3%A3o%20%26%20%5B1%5D.sfc")" 201
ok igual "$(sha256sum <"$J/snes/Ação & [1].sfc")" "$(sha256sum </tmp/g200)"
ok estado "$(tr '\n' ' ' </tmp/est$N)" "estado=pronto nome=Ação & [1].sfc chegou=200000000 total=200000000 "
ok "put por cima" "$(c -T /etc/hostname "$U/snes/A%C3%A7%C3%A3o%20%26%20%5B1%5D.sfc")" 204
ok "put em pedacos" "$(cat /tmp/g200 | c -T - $U/snes/ped.sfc)" 201
ok igual "$(sha256sum <$J/snes/ped.sfc)" "$(sha256sum </tmp/g200)"
ok trecho "$(curl -s -r 1000-1999 $U/snes/ped.sfc | sha256sum)" "$(tail -c +1001 /tmp/g200 | head -c 1000 | sha256sum)"
ok "trecho do fim" "$(curl -s -r -10 $U/snes/ped.sfc | sha256sum)" "$(tail -c 10 /tmp/g200 | sha256sum)"
ok baixar "$(curl -s $U/snes/ped.sfc | sha256sum)" "$(sha256sum </tmp/g200)"
ok "put na raiz" "$(c -T /etc/hostname $U/solto.zip)" 403
ok "put sem pasta" "$(c -T /etc/hostname $U/snes/nada/solto.zip)" 409
ok "vazio" "$(c -T /dev/null $U/snes/v.zip)" 201
ok "nao cabe" "$(printf 'PUT /snes/g.iso HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Length: 99999999999999\r\n\r\nabc' | timeout 5 nc -q3 127.0.0.1 $N | head -1 | cut -d' ' -f2)" 507
ok "tamanho negativo" "$(printf 'PUT /snes/g.iso HTTP/1.1\r\nHost: 127.0.0.1\r\nContent-Length: -5\r\n\r\n' | timeout 5 nc -q3 127.0.0.1 $N | head -1 | cut -d' ' -f2)" 400
ok "outro site" "$(c -X DELETE -H 'Origin: http://mau.com' $U/snes/v.zip)" 403
ok "outro nome" "$(c -H 'Host: mau.com' $U/)" 403
ok "a propria pagina" "$(c -X DELETE -H "Origin: $U" $U/snes/v.zip)" 204
ok "apagar sistema" "$(c -X DELETE $U/snes)" 403
ok "apagar raiz" "$(c -X DELETE $U/)" 403
ok "criar pasta" "$(c -X MKCOL $U/psx/Jogo)" 201
ok "por na pasta" "$(c -T /etc/hostname $U/psx/Jogo/a.cue)" 201
ok "mover" "$(c -X MOVE -H "Destination: $U/psx/Jogo%202" $U/psx/Jogo)" 201
ok "apagar pasta" "$(c -X DELETE $U/psx/Jogo%202)" 204
ok "apagar link" "$(c -X DELETE $U/psx/etc) $([ -e /etc/hostname ] && echo inteiro)" "204 inteiro"
ok "lixo do Mac" "$(c -T /etc/hostname $U/snes/._a) $(ls -A $J/snes | grep -c '^\._')" "201 0"
( curl -s --limit-rate 5M -T /tmp/g200 $U/snes/meio.sfc >/dev/null 2>&1 & k=$!; sleep 1; cp /tmp/est$N /tmp/e2; ls $J/.m27/recebendo | wc -l >/tmp/e3; kill -9 $k; ); sleep 1
ok "recebendo" "$(head -1 /tmp/e2) $(cat /tmp/e3)" "estado=recebendo 1"
ok "queda no meio" "$(ls $J/.m27/recebendo $J/snes | grep -c 'meio\|^[0-9]')" 0
for i in 1 2 3 4 5 6 7 8; do curl -s -T /tmp/g200 $U/snes/p$i.sfc & done; wait $(jobs -p | grep -v "^$S$"); ok "oito juntos" "$(sha256sum $J/snes/p?.sfc | cut -c1-64 | sort -u | wc -l)" 1
( curl -s --limit-rate 5M -T /tmp/g200 $U/snes/meio.sfc >/dev/null 2>&1 & ); sleep 1; kill $S; wait $S; sleep .5
ok "fechar no meio" "$(ls $J/.m27/recebendo | wc -l) $(pgrep -f "$J $N" | wc -l)" "0 0"
echo "falhas: $f"
