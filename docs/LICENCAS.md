# Licenças

O que foi escrito para este projeto está sob a licença MIT (`LICENSE`): launcher, scripts, programas, seletor de partida, ferramentas e documentação.

Os remendos seguem a licença do programa que modificam:

| Remendo | Licença |
|---|---|
| `partida/kernel/`, `emulador/kernel_defconfig` | GPL-2.0 (Linux) |
| `buildroot/buildroot-2026.11.patch` | GPL-2.0 ou posterior (Buildroot) |
| `buildroot/package/retroarch/*.patch` | GPL-3.0 (RetroArch) |
| `buildroot/package/lr-*/*.patch` | a do emulador |
| `buildroot/driver-m27/mesa.patch` | MIT (Mesa) |
| `programas/umtprd/umtprd-m27.patch` | GPL-3.0 ou posterior (uMTP-Responder) |

Os textos estão em `licencas/`. O módulo `usb_f_ecm` é compilado do próprio Linux: GPL-2.0.

## Partes de terceiros

| Parte | Licença |
|---|---|
| Linux, BusyBox e Buildroot | GPL-2.0 |
| uMTP-Responder | GPL-3.0 ou posterior |
| RetroArch | GPL-3.0 |
| SDL2 | zlib |
| Mesa, com o remendo de `buildroot/driver-m27`; libdrm | MIT, na maior parte |
| glibc; libgcc e libstdc++ | LGPL-2.1 ou posterior; GPL-3.0 com a exceção de biblioteca do GCC |
| alsa-lib; alsa-utils | LGPL-2.1 ou posterior; GPL-2.0 |
| eudev; kmod; libblkid (util-linux) | GPL-2.0 e LGPL-2.1; LGPL-2.1; LGPL-2.1 ou posterior |
| exfatprogs; dosfstools | GPL-2.0; GPL-3.0 |
| FreeType; expat; zlib | FreeType License ou GPL-2.0; MIT; zlib |
| wpa_supplicant; libnl, dentro dele | BSD; LGPL-2.1 |
| Lista de certificados `ca-certificates.crt` | MPL-2.0 (Mozilla) |
| curl; mbedTLS | licença do curl; Apache-2.0 ou GPL-2.0 |
| Ícones dos sistemas (tema XMB "monochrome" do libretro) | CC BY 4.0 |
| Fontes Inter, Chakra Petch, Manrope, Pixelify Sans e Share Tech Mono; Roboto | OFL; Apache-2.0 |
| `stb_*.h` | domínio público ou MIT |
| `adbd` | Apache-2.0 (Android), binário do aparelho |
| Firmware `rtlwifi` | redistribuível, licença da Realtek |
| Carregador no começo da imagem | da Rockchip, fechado, copiado do cartão do aparelho |

**Emuladores.** Cada núcleo tem a sua licença, no repositório indicado em `buildroot/package`. Snes9x, Genesis Plus GX, PicoDrive, FBNeo e MAME 2003-Plus **não permitem uso comercial**: a imagem não pode ser vendida nem vir em aparelho vendido.

**Capas.** Os nomes e endereços do índice vêm do LaunchBox Games Database. As imagens não estão na distribuição: o console as baixa quando se pede. O LaunchBox não publicou termos para programas de terceiros.

## Telas do README
As capas e fotos que aparecem em `docs/telas` são de jogos livres, tiradas dos catálogos [gbdev/database](https://github.com/gbdev/database), [gbadev-org/games](https://github.com/gbadev-org/games) e [nesdev-org/homebrew-db](https://github.com/nesdev-org/homebrew-db). A licença é a que o catálogo informa para o jogo:

| Jogo | Licença |
|---|---|
| Solar Guard, Galactic Quest, Pizza Palace | GPL-3.0 |
| Annalog, Thwaite | GPL-3.0 ou posterior |
| Postie | MIT |
