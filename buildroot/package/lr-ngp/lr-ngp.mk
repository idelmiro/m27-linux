# gerado por gerar-nucleos.py
LR_NGP_VERSION = a50d5ac288a81f2104ddf43195a4efdd15c72227
LR_NGP_SITE = $(call github,libretro,beetle-ngp-libretro,$(LR_NGP_VERSION))
LR_NGP_DEPENDENCIES = zlib

define LR_NGP_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" a50d5ac" 
endef

define LR_NGP_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/mednafen_ngp_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/mednafen_ngp_libretro.so
endef

$(eval $(generic-package))
