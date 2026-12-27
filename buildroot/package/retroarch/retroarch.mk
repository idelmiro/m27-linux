RETROARCH_VERSION = v1.22.2
RETROARCH_SITE = $(call github,libretro,RetroArch,$(RETROARCH_VERSION))
RETROARCH_LICENSE = GPL-3.0+
RETROARCH_LICENSE_FILES = COPYING
RETROARCH_DEPENDENCIES = host-pkgconf alsa-lib freetype libdrm libegl libgles udev zlib

RETROARCH_CONF_OPTS = \
	--prefix=/usr --sysconfdir=/etc \
	--enable-kms --enable-egl --enable-opengles --enable-neon --enable-floathard \
	--enable-udev --enable-alsa --enable-freetype --enable-threads --enable-rgui \
	--disable-opengles3 --disable-opengl_core --disable-opengl1 --disable-vulkan \
	--disable-x11 --disable-wayland --disable-sdl --disable-sdl2 --disable-qt \
	--disable-pulse --disable-jack --disable-oss --disable-tinyalsa \
	--disable-ffmpeg --disable-mpv --disable-v4l2 --disable-cg --disable-ssa \
	--disable-networking --disable-cheevos --disable-discord --disable-translate \
	--disable-online_updater --disable-accessibility --disable-systemd --disable-dbus \
	--disable-xmb --disable-ozone --disable-materialui --disable-gfx_widgets \
	--disable-slang --disable-glslang --disable-spirv_cross --disable-crtswitchres \
	--disable-cdrom --disable-libusb --disable-hid --disable-blissbox --disable-lua \
	--disable-builtinmbedtls --disable-builtinzlib --disable-bsv_movie

define RETROARCH_CONFIGURE_CMDS
	cd $(@D) && $(TARGET_CONFIGURE_OPTS) $(TARGET_CONFIGURE_ARGS) \
		CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \
		CROSS_COMPILE="$(TARGET_CROSS)" PKG_CONF_PATH="$(PKG_CONFIG_HOST_BINARY)" \
		./configure --host=$(GNU_TARGET_NAME) $(RETROARCH_CONF_OPTS)
endef

define RETROARCH_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) $(MAKE) -C $(@D)
	$(TARGET_CONFIGURE_OPTS) $(MAKE) -C $(@D)/gfx/video_filters compiler="$(TARGET_CC)" extra_flags="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)"
endef

define RETROARCH_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/retroarch $(TARGET_DIR)/usr/bin/retroarch
endef

$(eval $(generic-package))
