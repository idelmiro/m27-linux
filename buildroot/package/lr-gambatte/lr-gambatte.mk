# gerado por gerar-nucleos.py
LR_GAMBATTE_VERSION = c0d68b5558324305da54bd5d1a31af66c4b0bf5a
LR_GAMBATTE_SITE = $(call github,libretro,gambatte-libretro,$(LR_GAMBATTE_VERSION))
LR_GAMBATTE_DEPENDENCIES = zlib

define LR_GAMBATTE_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile.libretro platform=unix GIT_VERSION=" c0d68b5" 
endef

define LR_GAMBATTE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/gambatte_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/gambatte_libretro.so
endef

$(eval $(generic-package))
