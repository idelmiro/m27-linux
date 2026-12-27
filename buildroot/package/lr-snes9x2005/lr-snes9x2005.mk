# gerado por gerar-nucleos.py
LR_SNES9X2005_VERSION = a79dfe9047e7fec58808aefe48ad2bf499c7af11
LR_SNES9X2005_SITE = $(call github,libretro,snes9x2005,$(LR_SNES9X2005_VERSION))
LR_SNES9X2005_DEPENDENCIES = zlib

define LR_SNES9X2005_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" a79dfe9" USE_BLARGG_APU=1
endef

define LR_SNES9X2005_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/snes9x2005_plus_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/snes9x2005_plus_libretro.so
endef

$(eval $(generic-package))
