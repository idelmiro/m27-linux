#!/bin/bash
# Baixa os emuladores de N64, PSP, Dreamcast e NDS e empacota para o Buildroot.   uso: fontes-3d.sh PASTA_DE_TRABALHO BR2_DL_DIR
# Clona de novo só o que falta. O freetype do Flycast (gitlab.freedesktop.org) não é usado no núcleo libretro.
set -e; T=$1; D=$2; mkdir -p $T; cd $T
pega() { # pasta url commit
	[ -d $1/.git ] && return; git init -q $1; git -C $1 fetch -q --depth 1 $2 $3; git -C $1 checkout -q FETCH_HEAD; }
pega pn64 https://github.com/libretro/parallel-n64 28360d2b0f9782c77610e5a69fbcc3cbe41785d4
pega pp https://github.com/hrydgard/ppsspp facf1f401c5fe1cf56c66463352c80ec1f2f7419
pega fc https://github.com/flyinghead/flycast b515623c6a88a10b76417891119cbe5c02faee23
pega nds https://github.com/libretro/desmume 95b4d798731caa809125b6c3c11d17cc332ff6ef
[ -n "$(ls pp/ext/zstd 2>/dev/null)" ] || git -C pp submodule update --init --recursive --depth 1
F="Vulkan-Headers VulkanMemoryAllocator glslang libjuice luabridge asio rcheevos xbyak websocketpp discord-rpc DreamPicoPort-API tinygettext libchdr"
for d in $F; do [ -n "$(ls fc/core/deps/$d 2>/dev/null)" ] || git -C fc submodule update --init --recursive --depth 1 core/deps/$d; done
junta() { # pasta pacote commit exclusões...
	mkdir -p $D/$2; local a=$D/$2/$2-$3.tar.gz p=$1; n=$2-$3; shift 3
	tar --sort=name --mtime=@0 --owner=0 --group=0 --numeric-owner --exclude=.git "$@" --transform "s,^$p,$n," -cf - $p | gzip -n >$a; sha256sum $a; }
junta pn64 lr-paralleln64 $(git -C pn64 rev-parse HEAD) '--exclude=*.o' '--exclude=*.so' '--exclude=*.d'
junta pp lr-ppsspp $(git -C pp rev-parse HEAD) --exclude=pp/pspautotests --exclude=pp/frametests --exclude=pp/SDL/macOS --exclude=pp/icons
junta fc lr-flycast $(git -C fc rev-parse HEAD) --exclude=fc/core/deps/SDL --exclude=fc/core/deps/oboe
junta nds lr-desmume $(git -C nds rev-parse HEAD)
