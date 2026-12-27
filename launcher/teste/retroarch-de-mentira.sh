#!/bin/sh
# MODO: normal (6 s), falha (sai com erro), travado (ignora o pedido de fechar)
echo "ARGS $*"
case "$MODO" in
    falha) exit 1 ;;
    travado) trap '' TERM; exec sleep 40 ;;
    *) exec sleep 6 ;;
esac
