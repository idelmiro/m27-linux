# O .tar.gz vem de fontes-3d.sh
LR_DESMUME_VERSION = 95b4d798731caa809125b6c3c11d17cc332ff6ef
LR_DESMUME_SITE = $(call github,libretro,desmume,$(LR_DESMUME_VERSION))

# sem libpcap (rede) nem OpenGL de mesa: o Makefile liga os dois em qualquer Linux
define LR_DESMUME_SEM_GL_NEM_PCAP
	$(SED) '/CXXFLAGS += -DHAVE_OPENGL -std=gnu++11/d' $(@D)/desmume/src/frontend/libretro/Makefile.libretro
	$(SED) 's/defined(WEBOS)$$/defined(WEBOS) || defined(SEM_PCAP)/' $(@D)/desmume/src/wifi.cpp
endef
LR_DESMUME_POST_PATCH_HOOKS += LR_DESMUME_SEM_GL_NEM_PCAP

define LR_DESMUME_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS) -std=gnu++17 -DSEM_PCAP" \
		$(MAKE) -C $(@D)/desmume/src/frontend/libretro -f Makefile.libretro platform=unix-armv-neon-hardfloat \
		DESMUME_JIT=0 DESMUME_JIT_ARM=1 DESMUME_OPENGL=0 DESMUME_OPENGL_CORE=0 LIBS=-lpthread GIT_VERSION=" 95b4d79"
endef

define LR_DESMUME_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/desmume/src/frontend/libretro/desmume_libretro.so $(TARGET_DIR)/usr/lib/libretro/desmume_libretro.so
endef

$(eval $(generic-package))
