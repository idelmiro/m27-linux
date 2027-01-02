CC = arm-linux-gnueabihf-gcc
build/m27-guarda: m27-guarda.c
	mkdir -p build; $(CC) -O2 -Wall -Wextra -mcpu=cortex-a9 -static -s -o $@ m27-guarda.c
# para os testes no PC
build/m27-guarda-pc: m27-guarda.c
	mkdir -p build; cc -O2 -Wall -Wextra -o $@ m27-guarda.c
