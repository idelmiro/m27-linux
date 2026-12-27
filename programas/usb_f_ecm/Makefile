# Placa de rede pelo cabo (CDC ECM) como módulo: embutida, exigiria regravar a partição kernel, que está quase cheia.
# O código é o do próprio Linux. Uso: make KSRC=linux-7.4 KOBJ=saida-do-kernel   (kernel já compilado com a mesma configuração)
# Depois, copiar usb_f_ecm.ko para PROGRAMAS/lib/modules/7.4.0-m27/kernel/drivers/usb/gadget/function/
KOBJ ?= $(KSRC)
F = $(KSRC)/drivers/usb/gadget/function
ifneq ($(KERNELRELEASE),)
obj-m := usb_f_ecm.o
usb_f_ecm-y := f_ecm.o
else
all:
	cp $(F)/f_ecm.c $(F)/u_ether.h $(F)/u_ecm.h $(F)/u_ether_configfs.h .
	$(MAKE) -C $(KOBJ) M=$(CURDIR) ARCH=arm CROSS_COMPILE=arm-linux-gnueabihf- modules
endif
