#!/usr/bin/env python3
"""Escreve package/lr-*/ (um pacote do Buildroot por emulador) a partir da tabela abaixo."""
import hashlib, os, shutil, sys
AQUI = os.path.dirname(os.path.abspath(__file__))
# pacote, repositório, commit, pasta do make, arquivo do make, opções, saída, descrição
T = [
 ("fceumm", "libretro-fceumm", "Makefile.libretro", "", "fceumm", "NES"),
 ("gambatte", "gambatte-libretro", "Makefile.libretro", "", "gambatte", "Game Boy e Game Boy Color"),
 ("gpsp", "gpsp", "Makefile", "HAVE_DYNAREC=1 CPU_ARCH=arm", "gpsp", "Game Boy Advance (recompilador ARM)"),
 ("mgba", "mgba", "", "", "mgba", "Game Boy Advance, mais fiel e mais pesado"),
 ("snes9x2005", "snes9x2005", "Makefile", "USE_BLARGG_APU=1", "snes9x2005_plus", "Super Nintendo, o mais leve"),
 ("genesisplusgx", "Genesis-Plus-GX", "Makefile.libretro", "", "genesis_plus_gx", "Mega Drive, Master System, Game Gear e Sega CD"),
 ("picodrive", "picodrive", "Makefile.libretro", "", "picodrive", "Mega Drive e 32X (recompilador ARM)"),
 ("pcsxrearmed", "pcsx_rearmed", "Makefile.libretro", "", "pcsx_rearmed", "PlayStation (recompilador e video em NEON)"),
 ("pcefast", "beetle-pce-fast-libretro", "Makefile", "", "mednafen_pce_fast", "PC Engine"),
 ("ngp", "beetle-ngp-libretro", "Makefile", "", "mednafen_ngp", "Neo Geo Pocket"),
 ("wswan", "beetle-wswan-libretro", "Makefile", "", "mednafen_wswan", "WonderSwan"),
 ("stella2014", "stella2014-libretro", "Makefile", "", "stella2014", "Atari 2600"),
 ("prosystem", "prosystem-libretro", "Makefile", "", "prosystem", "Atari 7800"),
 ("mame2003plus", "mame2003-plus-libretro", "Makefile", "", "mame2003_plus", "Fliperama"),
 ("fbneo", "FBNeo", "Makefile", "", "fbneo", "Fliperama, Neo Geo e CPS"),
]
extra_c = {"picodrive": " -Wno-error=incompatible-pointer-types"}   # dr_mp3 com o gcc 15
sub = {"fbneo": "/src/burner/libretro"}
commits = dict(l.split() for l in open(os.path.join(AQUI, "commits.txt")))
gh = sys.argv[1] if len(sys.argv) > 1 else None   # pasta com os .tar.gz já baixados
dl = sys.argv[2] if len(sys.argv) > 2 else None
conf = 'menu "Emuladores do M27"\n'
for n, repo, mk, op, so, desc in T:
    p, V = f"lr-{n}", f"LR_{n.upper()}"
    d = f"{AQUI}/package/{p}"; os.makedirs(d, exist_ok=True); c = commits[repo]
    conf += f'source "$BR2_EXTERNAL_M27_PATH/package/{p}/Config.in"\n'
    open(d + "/Config.in", "w").write(f"config BR2_PACKAGE_{V}\n\tbool \"{p}\"\n\tdepends on BR2_INSTALL_LIBSTDCPP\n\tselect BR2_PACKAGE_ZLIB\n\thelp\n\t  {desc}. Nucleo libretro.\n")
    git = n == "picodrive"
    site = f"{V}_SITE = https://github.com/libretro/{repo}\n{V}_SITE_METHOD = git\n{V}_GIT_SUBMODULES = YES" if git else f"{V}_SITE = $(call github,libretro,{repo},$({V}_VERSION))"
    open(f"{d}/{p}.mk", "w").write(f"""# gerado por gerar-nucleos.py
{V}_VERSION = {c}
{site}
{V}_DEPENDENCIES = zlib

define {V}_BUILD_CMDS
	$(TARGET_CONFIGURE_OPTS) CFLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS){extra_c.get(n, "")}" CXXFLAGS="$(TARGET_CXXFLAGS) $(M27_NUCLEO_CFLAGS)" \\
		$(MAKE) -C $(@D){sub.get(n, "")} -f {mk} platform=unix GIT_VERSION=" {c[:7]}" {op}
endef

define {V}_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $(@D){sub.get(n, "")}/{so}_libretro.so \\
		$(TARGET_DIR)/usr/lib/libretro/{so}_libretro.so
endef

$(eval $(generic-package))
""")
    if n == "mgba":   # este usa CMake
        open(f"{d}/{p}.mk", "w").write(f"""# gerado por gerar-nucleos.py
{V}_VERSION = {c}
{site}
{V}_DEPENDENCIES = zlib
{V}_SUPPORTS_IN_SOURCE_BUILD = NO
{V}_CONF_OPTS = -DBUILD_LIBRETRO=ON -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_SHARED=OFF -DBUILD_STATIC=OFF \\
	-DUSE_FFMPEG=OFF -DUSE_SQLITE3=OFF -DUSE_DISCORD_RPC=OFF -DENABLE_DEBUGGERS=OFF -DENABLE_SCRIPTING=OFF -DUSE_LUA=OFF \\
	-DCMAKE_C_FLAGS="$(TARGET_CFLAGS) $(M27_NUCLEO_CFLAGS)"

define {V}_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0644 $({V}_BUILDDIR)/{so}_libretro.so \\
		$(TARGET_DIR)/usr/lib/libretro/{so}_libretro.so
endef

$(eval $(cmake-package))
""")
    a = f"{gh}/{repo}-{c}.tar.gz"
    if gh and not git:
        nome = f"{p}-{c}.tar.gz"
        h = hashlib.sha256(open(a, "rb").read()).hexdigest()
        open(f"{d}/{p}.hash", "w").write(f"# calculado aqui\nsha256  {h}  {nome}\n")
        os.makedirs(f"{dl}/{p}", exist_ok=True); shutil.copy(a, f"{dl}/{p}/{nome}")
# conserto específico do FBNeo
HOOK = r"""# O gcc 15.3 não termina de compilar este arquivo com -O3; com -O2 leva 1 segundo.
define LR_FBNEO_O2
	echo '../../burn/drv/pre90s/d_mcr68.o: CXXFLAGS += -O2' >> $(@D)/src/burner/libretro/Makefile
	# salto indireto com 1656 destinos: o gcc também não termina; usa o switch do próprio FBNeo
	$(SED) 's/^#if defined(__GNUC__)$$/#if 0/' $(@D)/src/cpu/tms57002/tms57002.cpp
endef
LR_FBNEO_POST_PATCH_HOOKS += LR_FBNEO_O2

"""
f = AQUI + "/package/lr-fbneo/lr-fbneo.mk"
t = open(f).read().replace("define LR_FBNEO_BUILD_CMDS", HOOK + "define LR_FBNEO_BUILD_CMDS", 1)
open(f, "w").write(t)

# estes três têm receita própria; as fontes vêm de fontes-3d.sh
for n in ("paralleln64", "ppsspp", "flycast", "desmume"):
    conf += f'source "$BR2_EXTERNAL_M27_PATH/package/lr-{n}/Config.in"\n'
open(AQUI + "/package/nucleos.in", "w").write(conf + "endmenu\n")
