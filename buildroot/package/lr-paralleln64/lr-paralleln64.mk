# O .tar.gz vem de fontes-3d.sh, que junta os submódulos
LR_PARALLELN64_VERSION = 28360d2b0f9782c77610e5a69fbcc3cbe41785d4
LR_PARALLELN64_SITE = $(call github,libretro,parallel-n64,$(LR_PARALLELN64_VERSION))
LR_PARALLELN64_DEPENDENCIES = libegl libgles zlib

define LR_PARALLELN64_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) platform=unix-armv7-neon-gles ARCH=arm CC_AS="$(TARGET_CC)" GIT_VERSION=" 28360d2"
endef

define LR_PARALLELN64_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/parallel_n64_libretro.so $(TARGET_DIR)/usr/lib/libretro/parallel_n64_libretro.so
endef

$(eval $(generic-package))
