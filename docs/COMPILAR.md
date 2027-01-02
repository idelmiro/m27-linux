# Compilar

Feito no Ubuntu 24.04, com `gcc-arm-linux-gnueabihf`, `g++-arm-linux-gnueabihf`, `cmake`, `squashfs-tools`, `e2fsprogs`, `kmod` e `python3-pil`.

O launcher e o `m27-guarda` da 2.2 foram compilados no Debian 13. De onde vem cada binário distribuído está no fim, em "Origem e reprodução".

## 1. Kernel e partida
```
tar xf linux-7.4.tar.xz && patch -d linux-7.4 -p1 <partida/kernel/linux-7.4-m27.patch
bash partida/compilar.sh linux-7.4 BUSYBOX ADBD saida/
python3 partida/seletor/prova.py       # opcional: o seletor no QEMU; ver o começo do arquivo
```
`BUSYBOX` é o do pacote `busybox-static` para armhf. `ADBD` é o `/sbin/adbd` do ramdisk Android 4.4 do aparelho. Saem `kernel.img`, `boot.img`, `recovery.img` e `lib/modules`.

## 2. Launcher
```
sh launcher/sdl/compilar-sdl.sh arm PASTA_DA_SDL     # SDL 2.32.10; "pc" para testar no computador
LC_ALL=pt_BR.UTF-8 make -C launcher ALVO=arm
```
O idioma define a ordem em que as figuras são embutidas; com outro, o programa é igual no funcionamento, mas não byte a byte.

No computador: `make -C launcher`, `python3 launcher/teste/montar.py` e os testes `launcher/teste/testar_*.py`.

## 3. Programas
- `programas/m27-rede`, `programas/m27-cabo` e `programas/m27-guarda`: `make`.
- `programas/m27-capas`: `dependencias.sh`, depois `make ALVO=arm DEP=...`. O índice sai do `Metadata.zip` do LaunchBox com `gerar-indice.py`.
- `programas/usb_f_ecm`: módulo da rede pelo cabo; `make KSRC=linux-7.4`, com o kernel já compilado pelo passo 1, e copiar para `PROGRAMAS/lib/modules/7.4.0-m27/kernel/drivers/usb/gadget/function/`.
- `programas/umtprd`: [uMTP-Responder](https://github.com/viveris/uMTP-Responder) com o remendo da pasta.
- `programas/wpa_supplicant`: versão 2.11 com o `config` da pasta e libnl estática.
- Firmware `rtlwifi/*.bin`: do [linux-firmware](https://git.kernel.org/pub/scm/linux/kernel/git/firmware/linux-firmware.git).

## 4. Raiz do sistema (Buildroot 2026.11)
```
patch -d buildroot-2026.11 -p1 <buildroot/buildroot-2026.11.patch
bash buildroot/fontes-3d.sh TRABALHO buildroot-2026.11/dl
make -C buildroot-2026.11 BR2_EXTERNAL=$PWD/buildroot m27_defconfig
make -C buildroot-2026.11
```

## 5. Juntar tudo
```
fakeroot bash ferramentas/montar-sistema.sh BASE PROGRAMAS m27-jogos-2.2.sqfs
python3 ferramentas/montar-imagem.py CARTAO.img saida/ m27-jogos-2.2.sqfs m27-linux-2.2.img
```
`BASE` é `output/target` do Buildroot ou um `.sqfs` já pronto do sistema. `PROGRAMAS` é a pasta com o que foi feito nos passos 1 a 3. De `CARTAO.img` só são lidos os primeiros 8 MB: o carregador Rockchip e a tabela de partições.

## 6. Ensaio no QEMU
`emulador/q.py` abre a imagem do cartão com o ramdisk de verdade e um kernel para a máquina `virt` (`emulador/kernel_defconfig`, sobre o mesmo código). A tela, o som e o carregador do console não são imitados.

Para o carregador, há `python3 partida/seletor/prova-loader.py m27-linux-2.2.img` (precisa de `pip install unicorn`): ele roda o código do carregador que está na própria imagem e mostra se as três partições de partida são aceitas. **Rode sempre que mudar uma delas**, antes de gravar um cartão.

## Origem e reprodução

**Refeitos a partir deste código, com resultado idêntico byte a byte ao distribuído:**

| Binário | Como | SHA-256 |
|---|---|---|
| `usr/bin/m27-launcher` | passo 2 | `9cd5140e2205c56668b51b2775029af165444a94d2094a1e5740d5876e1075a2` |
| `usr/sbin/m27-guarda` | passo 3 | `c581dc4f9bb9207d71f906cc96a4f5b47bf935046807b30410d2bac2302ee75e` |
| ramdisk do `kernel.img` | `partida/initramfs/montar.py`, com os binários prontos da lista abaixo | `ad130c893cc01eac31754262540dd3d4b388efb6a395b78f4d78a223210ca9db` |

Ferramentas usadas: Debian 13, `g++-14-arm-linux-gnueabihf` 14.2.0-19cross1, `binutils-arm-linux-gnueabihf` 2.44-3, `libc6-dev-armhf-cross` 2.41-11cross1 e make 4.4.1. Com outras versões, o resultado muda.

**Prontos, usados como estavam e não recompilados na 2.2:**

| Binário | Origem |
|---|---|
| `libSDL2.a`, dentro do launcher | SDL 2.32.10, `launcher/sdl/compilar-sdl.sh`, no Ubuntu 24.04 (GCC 13.3). SHA-256 `05ffd00f296b770352e9b2c936694a907324bbf132034fcdb41291f95f104a49`. Não vem neste código: uma SDL refeita em outro lugar pode mudar o hash do launcher |
| Kernel e módulos | passo 1. Na 2.2 só o ramdisk foi trocado dentro do kernel já compilado |
| `busybox` e `m27carregando` do ramdisk | `busybox-static` do Ubuntu para armhf; `partida/carregando` |
| `adbd` do ramdisk e carregador no começo da imagem | do próprio aparelho, sem código-fonte aqui |
| Raiz do sistema, RetroArch, emuladores e Mesa | passo 4, feito antes. A receita foi enxugada depois e **não foi rodada de novo do zero** |
| Driver de vídeo do N64, Dreamcast e PSP | `buildroot/driver-m27` |
| `m27-rede`, `m27-capas`, `m27-cabo`, `umtprd`, `wpa_supplicant`, `usb_f_ecm` | passo 3, feitos antes |
