# make            versão do console; make CC=gcc para o PC. Gera também a página com a lista de sistemas.
CC = arm-linux-gnueabihf-gcc
ARQ = $(if $(findstring arm,$(CC)),-mcpu=cortex-a9 -mfpu=neon)
build/m27-rede: m27-rede.c build/rede.html
	$(CC) -O2 -Wall $(ARQ) -static -s -o $@ m27-rede.c
build/rede.html: pagina.html pagina.py ../../sistema/etc/m27/sistemas.conf
	mkdir -p build; python3 pagina.py pagina.html ../../sistema/etc/m27/sistemas.conf $@
