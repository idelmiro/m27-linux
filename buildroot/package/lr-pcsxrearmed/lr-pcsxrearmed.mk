# gerado por gerar-nucleos.py
LR_PCSXREARMED_VERSION = e18c57469424764a191275868fa292da5899cb42
LR_PCSXREARMED_SITE = $(call github,libretro,pcsx_rearmed,$(LR_PCSXREARMED_VERSION))
LR_PCSXREARMED_DEPENDENCIES = zlib

define LR_PCSXREARMED_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile.libretro platform=unix GIT_VERSION=" e18c574" 
endef

define LR_PCSXREARMED_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/pcsx_rearmed_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/pcsx_rearmed_libretro.so
endef

$(eval $(generic-package))
