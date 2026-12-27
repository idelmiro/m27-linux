# O .tar.gz vem de fontes-3d.sh, que junta os submódulos
LR_PPSSPP_VERSION = facf1f401c5fe1cf56c66463352c80ec1f2f7419
LR_PPSSPP_SITE = $(call github,hrydgard,ppsspp,$(LR_PPSSPP_VERSION))
LR_PPSSPP_DEPENDENCIES = libegl libgles zlib
LR_PPSSPP_SUPPORTS_IN_SOURCE_BUILD = NO
LR_PPSSPP_BUILD_OPTS = --target ppsspp_libretro
LR_PPSSPP_CONF_OPTS = -DCMAKE_BUILD_TYPE=Release -DLIBRETRO=ON -DUSING_GLES2=ON -DUSING_EGL=ON -DARM=ON -DARMV7=ON \
	-DVULKAN=OFF -DUSING_X11_VULKAN=OFF -DUSE_DISCORD=OFF -DUSE_MINIUPNPC=OFF -DUSE_SYSTEM_LIBPNG=OFF -DUSE_CCACHE=OFF -DBUILD_SHARED_LIBS=OFF \
	-DCMAKE_C_FLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)" -DCMAKE_CXX_FLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)"

# as fontes e tabelas do PSP: m27-inicio liga esta pasta em /jogos/bios/PPSSPP
define LR_PPSSPP_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(LR_PPSSPP_BUILDDIR)/lib/ppsspp_libretro.so $(TARGET_DIR)/usr/lib/libretro/ppsspp_libretro.so
	mkdir -p $(TARGET_DIR)/usr/share/ppsspp
	cp -r $(@D)/assets/flash0 $(@D)/assets/compat.ini $(@D)/assets/ppge_atlas.zim $(@D)/assets/ppge_atlas.meta $(TARGET_DIR)/usr/share/ppsspp/
endef

$(eval $(cmake-package))
