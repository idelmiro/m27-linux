# Compilar

Feito no Ubuntu 24.04, com `gcc-arm-linux-gnueabihf`, `g++-arm-linux-gnueabihf`, `cmake`, `squashfs-tools`, `e2fsprogs`, `kmod` e `python3-pil`.

**O que foi compilado a partir deste repositório:** kernel, partida, launcher e a montagem do sistema e da imagem. A raiz do Buildroot e os programas de `programas/` são binários feitos antes; a receita do Buildroot foi enxugada depois e **não foi rodada de novo do zero**.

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
make -C launcher ALVO=arm
```
No computador: `make -C launcher`, `python3 launcher/teste/montar.py` e os testes `launcher/teste/testar_*.py`.

## 3. Programas
- `programas/m27-rede` e `programas/m27-cabo`: `make`.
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
fakeroot bash ferramentas/montar-sistema.sh BASE PROGRAMAS m27-jogos-2.0.sqfs
python3 ferramentas/montar-imagem.py CARTAO.img saida/ m27-jogos-2.0.sqfs m27-linux-2.0.img
```
`BASE` é `output/target` do Buildroot ou um `.sqfs` já pronto do sistema. `PROGRAMAS` é a pasta com o que foi feito nos passos 1 a 3. De `CARTAO.img` só são lidos os primeiros 8 MB: o carregador Rockchip e a tabela de partições.

## 6. Ensaio no QEMU
`emulador/q.py` abre a imagem do cartão com o ramdisk de verdade e um kernel para a máquina `virt` (`emulador/kernel_defconfig`, sobre o mesmo código). A tela, o som e o carregador do console não são imitados.

Para o carregador, há `python3 partida/seletor/prova-loader.py m27-linux-2.0.img` (precisa de `pip install unicorn`): ele roda o código do carregador que está na própria imagem e mostra se as três partições de partida são aceitas. **Rode sempre que mudar uma delas**, antes de gravar um cartão.
