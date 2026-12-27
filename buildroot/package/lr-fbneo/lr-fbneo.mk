# gerado por gerar-nucleos.py
LR_FBNEO_VERSION = a60bc9f09865d36704296aad0e8d0dbe7d528957
LR_FBNEO_SITE = $(call github,libretro,FBNeo,$(LR_FBNEO_VERSION))
LR_FBNEO_DEPENDENCIES = zlib

# O gcc 15.3 não termina de compilar este arquivo com -O3; com -O2 leva 1 segundo.
define LR_FBNEO_O2
	echo '../../burn/drv/pre90s/d_mcr68.o: CXXFLAGS += -O2' >> $(@D)/src/burner/libretro/Makefile
	# salto indireto com 1656 destinos: o gcc também não termina; usa o switch do próprio FBNeo
	$(SED) 's/^#if defined(__GNUC__)$$/#if 0/' $(@D)/src/cpu/tms57002/tms57002.cpp
endef
LR_FBNEO_POST_PATCH_HOOKS += LR_FBNEO_O2

define LR_FBNEO_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D)/src/burner/libretro -f Makefile platform=unix GIT_VERSION=" a60bc9f" 
endef

define LR_FBNEO_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/src/burner/libretro/fbneo_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/fbneo_libretro.so
endef

$(eval $(generic-package))
