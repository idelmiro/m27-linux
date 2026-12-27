# gerado por gerar-nucleos.py
LR_FCEUMM_VERSION = 38901d3a18270a1c95870232501b3fce603dded4
LR_FCEUMM_SITE = $(call github,libretro,libretro-fceumm,$(LR_FCEUMM_VERSION))
LR_FCEUMM_DEPENDENCIES = zlib

define LR_FCEUMM_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile.libretro platform=unix GIT_VERSION=" 38901d3" 
endef

define LR_FCEUMM_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/fceumm_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/fceumm_libretro.so
endef

$(eval $(generic-package))
