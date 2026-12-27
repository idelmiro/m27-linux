# gerado por gerar-nucleos.py
LR_WSWAN_VERSION = 77d26500ac23f7d30ecfd4014a9ce2bdcbe67963
LR_WSWAN_SITE = $(call github,libretro,beetle-wswan-libretro,$(LR_WSWAN_VERSION))
LR_WSWAN_DEPENDENCIES = zlib

define LR_WSWAN_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		$(MAKE) -C $(@D) -f Makefile platform=unix GIT_VERSION=" 77d2650" 
endef

define LR_WSWAN_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D)/mednafen_wswan_libretro.so \
		$(TARGET_DIR)/usr/lib/libretro/mednafen_wswan_libretro.so
endef

$(eval $(generic-package))
