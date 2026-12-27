# gerado por gerar-nucleos.py
LR_PCEFAST_VERSION = 2e08e70fdb558ad865b738d48ffab5b03c4716e7
LR_PCEFAST_SITE = $(call github,libretro,beetle-pce-fast-libretro,$(LR_PCEFAST_VERSION))
LR_PCEFAST_DEPENDENCIES = zlib

define LR_PCEFAST_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" 2e08e70" 
endef

define LR_PCEFAST_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/mednafen_pce_fast_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/mednafen_pce_fast_libretro.so
endef

$(eval $(generic-package))
