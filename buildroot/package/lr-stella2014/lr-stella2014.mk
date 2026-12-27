# gerado por gerar-nucleos.py
LR_STELLA2014_VERSION = 7d1361e407e63f29e52892655069e5fb4096e691
LR_STELLA2014_SITE = $(call github,libretro,stella2014-libretro,$(LR_STELLA2014_VERSION))
LR_STELLA2014_DEPENDENCIES = zlib

define LR_STELLA2014_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" 7d1361e" 
endef

define LR_STELLA2014_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/stella2014_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/stella2014_libretro.so
endef

$(eval $(generic-package))
