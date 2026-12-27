# gerado por gerar-nucleos.py
LR_PICODRIVE_VERSION = dbdec263599e9aed2a845899ee7e2c32ee74ef0c
LR_PICODRIVE_SITE = https://github.com/libretro/picodrive
LR_PICODRIVE_SITE_METHOD = git
LR_PICODRIVE_GIT_SUBMODULES = YES
LR_PICODRIVE_DEPENDENCIES = zlib

define LR_PICODRIVE_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS) -Wno-error=incompatible-pointer-types" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile.libretro platform=unix GIT_VERSION=" dbdec26" 
endef

define LR_PICODRIVE_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/picodrive_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/picodrive_libretro.so
endef

$(eval $(generic-package))
