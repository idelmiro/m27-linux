CC = arm-linux-gnueabihf-gcc
build/m27-cabo: m27-cabo.c
	mkdir -p build; $(CC) -O2 -Wall -mcpu=cortex-a9 -static -s -o $@ m27-cabo.c
