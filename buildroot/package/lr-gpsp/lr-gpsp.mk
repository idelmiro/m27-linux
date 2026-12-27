# gerado por gerar-nucleos.py
LR_GPSP_VERSION = 80f75f870abed0d062e19c4746b8db9ec2c0286e
LR_GPSP_SITE = $(call github,libretro,gpsp,$(LR_GPSP_VERSION))
LR_GPSP_DEPENDENCIES = zlib

define LR_GPSP_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" 80f75f8" HAVE_DYNAREC=1 CPU_ARCH=arm
endef

define LR_GPSP_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/gpsp_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/gpsp_libretro.so
endef

$(eval $(generic-package))
