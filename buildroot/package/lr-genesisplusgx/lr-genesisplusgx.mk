# gerado por gerar-nucleos.py
LR_GENESISPLUSGX_VERSION = 51348f65738b0c75f4b8b4488fbc67645e3769af
LR_GENESISPLUSGX_SITE = $(call github,libretro,Genesis-Plus-GX,$(LR_GENESISPLUSGX_VERSION))
LR_GENESISPLUSGX_DEPENDENCIES = zlib

define LR_GENESISPLUSGX_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile.libretro platform=unix GIT_VERSION=" 51348f6" 
endef

define LR_GENESISPLUSGX_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/genesis_plus_gx_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/genesis_plus_gx_libretro.so
endef

$(eval $(generic-package))
