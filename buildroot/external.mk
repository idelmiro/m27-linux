# Modo ARM (nao Thumb-2): mais rapido no Cortex-A9 e exigido pelos recompiladores.
M27_NUCLEO_CFLAGS = -marm -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -fomit-frame-pointer
include $(sort $(wildcard $(BR2_EXTERNAL_M27_PATH)/package/*/*.mk))
