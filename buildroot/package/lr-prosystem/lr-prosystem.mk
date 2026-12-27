# gerado por gerar-nucleos.py
LR_PROSYSTEM_VERSION = 8a88014287c7a01cd568067e5a557d0a2b2a051f
LR_PROSYSTEM_SITE = $(call github,libretro,prosystem-libretro,$(LR_PROSYSTEM_VERSION))
LR_PROSYSTEM_DEPENDENCIES = zlib

define LR_PROSYSTEM_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" 8a88014" 
endef

define LR_PROSYSTEM_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/prosystem_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/prosystem_libretro.so
endef

$(eval $(generic-package))
