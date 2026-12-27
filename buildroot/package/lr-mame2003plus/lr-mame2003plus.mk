# gerado por gerar-nucleos.py
LR_MAME2003PLUS_VERSION = b713018f26dcc26c68bbca8cbe1665fd21a42388
LR_MAME2003PLUS_SITE = $(call github,libretro,mame2003-plus-libretro,$(LR_MAME2003PLUS_VERSION))
LR_MAME2003PLUS_DEPENDENCIES = zlib

define LR_MAME2003PLUS_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" b713018" 
endef

define LR_MAME2003PLUS_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/mame2003_plus_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/mame2003_plus_libretro.so
endef

$(eval $(generic-package))
