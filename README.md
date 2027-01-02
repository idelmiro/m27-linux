# M27 Linux

**[English version](#english)**

Sistema Linux de jogos para o console portátil **SJGAM M27** (RK3188, placa R10-V2.3, 512 MB). Ele roda inteiro do cartão microSD: kernel 7.4, RetroArch com 19 emuladores e um launcher próprio, em português, inglês e espanhol.

| Início | Sistemas |
|---|---|
| ![Início: último jogo em destaque e os jogados há pouco](docs/telas/inicio.png) | ![Sistemas: um cartão para cada sistema com jogos](docs/telas/sistemas.png) |
| **Lista de jogos** | **Salvos** |
| ![Lista de jogos do Game Boy, com a capa do escolhido](docs/telas/jogos.png) | ![Salvos: a foto de cada save de um jogo](docs/telas/salvos.png) |

Telas do launcher num cartão de exemplo, com [jogos livres](docs/LICENCAS.md#telas-do-readme). Os jogos não vêm no sistema.

## O console
| | |
|---|---|
| Processador | Rockchip RK3188, 4 núcleos Cortex-A9 a 1008 MHz |
| Memória | 512 MB |
| Vídeo | Mali-400 MP4, OpenGL ES 2.0 |
| Tela | 7 polegadas, 1024x600 |
| Controles | direcional, A, B, X, Y, L1, L2, R1, R2, SELECT, START, volume e duas alavancas com luz |
| Som | alto-falante e saída para fone |
| Ligações | HDMI, USB-C e microSD |
| Bateria | 3,7 V, 3000 mAh (na etiqueta); num teste com um jogo de PlayStation, foi de 97% a 6% em 2 h 47 min |
| Armazenamento | só o cartão microSD; não há memória interna |
| Não tem | Wi-Fi, Bluetooth, analógico de verdade nem bateria para o relógio |

As alavancas são chaves de quatro direções, e a direita repete A, B, X e Y. Os detalhes técnicos estão em [docs/HARDWARE.md](docs/HARDWARE.md).

## O que o sistema faz
**Jogar**
- Roda jogos de 23 sistemas (lista abaixo) e **ports**, programas feitos para o console, sem emulador ([como fazer um](docs/PORTS.md)).
- O Início mostra os últimos jogos; **A** começa um jogo novo e **X** continua de onde parou.
- Favoritos, coleções, tempo de jogo, e ordem por nome, mais jogados ou recentes. Os jogos aparecem em lista ou em grade de capas.

**Salvar**
- Guarda sozinho o ponto em que você saiu do jogo e mantém o anterior se o novo sair com defeito. DS, PSP e Dreamcast só guardam com SELECT + R1 ou no save do próprio jogo.
- Cada save manual vai para um espaço novo, com foto. A aba Salvos mostra todos.

**Organizar**
- L2/R2 sobre um jogo ou sistema abre as opções de classificar e ocultar. Nintendo 64, DS, PSP e Dreamcast vêm marcados como Experimental, com exceção de alguns jogos.

**Copiar jogos e capas**
- Pelo cabo USB (o console aparece no computador como "M27"), com o cartão num leitor (exFAT) ou por Wi-Fi, pelo navegador.
- Baixa capas e artes de fundo do LaunchBox Games Database, pelo nome do arquivo do jogo.
- A internet vem de um adaptador Wi-Fi USB ou de um celular Android ligado pelo cabo USB-C ("Tethering por Ethernet").

**TV e controles**
- Imagem em 720p e som na TV pela HDMI; ao ligar ou tirar o cabo, a tela troca sozinha.
- Controles USB na porta USB-C, por um hub com carregador. Testados: 8BitDo Ultimate 2 Wireless e dois controles genéricos, um no formato do SNES e outro no do NES.

**Ajustar**
- Português, inglês e espanhol, vários temas, brilho, volume, luz das alavancas e tela que apaga sozinha.

### Sistemas
| Fabricante | Sistemas |
|---|---|
| Nintendo | NES, Super Nintendo, Game Boy, Game Boy Color, Game Boy Advance, Nintendo 64, DS |
| Sega | Master System, Mega Drive, Game Gear, Sega CD, 32X, Dreamcast |
| Sony | PlayStation, PSP |
| SNK | Neo Geo, Neo Geo Pocket |
| Outros | Atari 2600, Atari 7800, PC Engine, WonderSwan, fliperama (FBNeo e MAME) |

Os sistemas até o PlayStation são os que melhor rodam. O Nintendo 64 chega perto da velocidade normal, com leves engasgos de som. Jogos 3D de DS, os de Dreamcast e os mais pesados de PSP ficam lentos.

### Atalhos dentro do jogo
| Botões | Ação |
|---|---|
| SELECT + START | sair do jogo |
| SELECT + R1 | salvar num espaço novo |
| SELECT + L1 | carregar o save mais novo |
| SELECT + R2 (segurar) | avanço rápido |
| SELECT + X | menu do jogo; o completo do RetroArch liga em START › Jogos |
| SELECT + Y | mostrar os quadros por segundo |
| SELECT + volume | brilho da tela |

## Instalar
Use um cartão microSD de 4 GB ou mais. **Não use o cartão original do console: guarde-o.** A gravação apaga tudo o que houver no cartão.

Baixe `m27-linux-2.2.img.gz` da [página de versões](https://github.com/idelmiro/m27-linux/releases) e escolha um dos caminhos:

### Pelo celular Android, com o EtchDroid
Precisa de um leitor de cartão USB ligado direto ao celular. O EtchDroid não grava no leitor interno do aparelho nem por hub.

1. Instale o [EtchDroid](https://play.google.com/store/apps/details?id=eu.depau.etchdroid).
2. **Descompacte a imagem.** O EtchDroid não abre `.gz`: use um aplicativo como o ZArchiver para obter `m27-linux-2.2.img`, que ocupa cerca de 1,4 GB.
3. Ponha o cartão no leitor e ligue o leitor ao celular.
4. No EtchDroid, toque em **Escrever imagem**, escolha o arquivo `.img`, depois o leitor, e confirme.
5. Espere ele gravar e conferir antes de tirar o leitor.

### Pelo Windows, com o balenaEtcher
Serve também no macOS e no Linux.

1. Instale o [balenaEtcher](https://etcher.io/).
2. Ponha o cartão no leitor do computador.
3. Em **Flash from file**, escolha `m27-linux-2.2.img.gz`. Não precisa descompactar.
4. Em **Select target**, escolha o cartão e confira o tamanho dele, para não apagar outro disco.
5. Clique em **Flash!** e espere gravar e conferir. Se o Windows oferecer formatar o cartão, cancele.

### Pelo Linux, com o `gravar.sh`
Baixe também `gravar.sh` e `SHA256SUMS`, para a mesma pasta. O script confere a imagem, recusa discos que não sejam um cartão em leitor e lê tudo de volta no fim.

```
lsblk -o NAME,SIZE,TRAN,MODEL
sudo bash gravar.sh m27-linux-2.2.img.gz /dev/sdX --conferir
sudo bash gravar.sh m27-linux-2.2.img.gz /dev/sdX
```

### Primeira vez no console
Ponha o cartão no console e ligue. Ele pergunta o idioma e cria a área de jogos no espaço que sobra.

## Pôr os jogos
Cada sistema tem uma pasta: `snes`, `gba`, `psx`, `megadrive` e assim por diante. Dentro dela, `imagens` guarda as capas e `fundos` as artes de fundo, com o mesmo nome do jogo.

Não vêm jogos nem BIOS: use os seus. As BIOS vão na pasta `bios`; sem `gba_bios.bin`, o Game Boy Advance usa outro emulador, o mGBA.

## Se algo der errado
- **"O sistema não foi encontrado no cartão":** reinicie. Se o aviso continuar, o arquivo do sistema falta ou está estragado: grave a imagem de novo.
- **Ajuste ruim em `/jogos/.m27`:** depois de três falhas seguidas, o launcher abre sem os ajustes do cartão.
- **O console não liga com o cartão:** grave o cartão de novo no computador. O cartão original continua funcionando como antes.

## O que foi testado
No console, com um cartão de 32 GB que já tinha o sistema e foi atualizado: jogos e som em 17 sistemas, TV, um port e saves de PSP e Dreamcast depois de cortes de energia. Nesse cartão, as 24 partidas registradas com a partida (kernel e ramdisk) desta imagem abriram.

Esta imagem completa também foi gravada num cartão novo e testada no console: instalação, cópia de jogos, alguns jogos abertos e reinício, sem problemas.

Não testados: Sega CD, 32X, MAME, WonderSwan, Atari 2600 e Atari 7800. Também não foram testadas a gravação com o EtchDroid e o balenaEtcher e a cópia de jogos com Windows ou Mac.

Também não foi testada a partida reserva do cartão (`recovery`), que abriria este mesmo sistema; se o console não ligar, regrave o cartão.

## O código
| Pasta | Conteúdo |
|---|---|
| `launcher/` | o menu (C++ e SDL2) |
| `sistema/` | scripts e ajustes que vão para a raiz do sistema |
| `programas/` | envio por Wi-Fi, capas, aviso do cabo HDMI, fechamento seguro dos jogos, rede pelo cabo (módulo do kernel), remendo do MTP |
| `partida/` | seletor de partida, ramdisk, mensagem "Carregando" e remendo do kernel |
| `buildroot/` | receita da raiz: RetroArch, emuladores, Mesa |
| `ferramentas/` | montar e gravar a imagem |
| `emulador/` | ensaio do cartão no QEMU |

Para compilar, veja [docs/COMPILAR.md](docs/COMPILAR.md). Sobre o aparelho, [docs/HARDWARE.md](docs/HARDWARE.md).

## Licença
O código deste projeto está sob a licença [MIT](LICENSE): use como quiser, mantendo o aviso de autoria. As partes de terceiros, inclusive os remendos do kernel, do RetroArch e dos emuladores, seguem as licenças delas: veja [docs/LICENCAS.md](docs/LICENCAS.md). **Alguns emuladores que vão na imagem proíbem uso comercial.** Projeto independente, sem ligação com o fabricante do console.

---

# English

Linux gaming system for the **SJGAM M27** handheld console (RK3188, R10-V2.3 board, 512 MB). It runs entirely from the microSD card: kernel 7.4, RetroArch with 19 emulators and its own launcher, in Portuguese, English and Spanish.

Screenshots are [at the top of the page](#m27-linux), taken from the launcher with a sample card and [free games](docs/LICENCAS.md#telas-do-readme). The games do not come with the system. The documents in the `docs` folder are in Portuguese.

## The console
| | |
|---|---|
| Processor | Rockchip RK3188, 4 Cortex-A9 cores at 1008 MHz |
| Memory | 512 MB |
| Graphics | Mali-400 MP4, OpenGL ES 2.0 |
| Screen | 7 inches, 1024x600 |
| Controls | D-pad, A, B, X, Y, L1, L2, R1, R2, SELECT, START, volume and two sticks with lights |
| Sound | speaker and headphone output |
| Connections | HDMI, USB-C and microSD |
| Battery | 3.7 V, 3000 mAh (on the label); in one test with a PlayStation game, it went from 97% to 6% in 2 h 47 min |
| Storage | microSD card only; there is no internal storage |
| Does not have | Wi-Fi, Bluetooth, true analog sticks or a clock battery |

The sticks are four-way switches, and the right one repeats A, B, X and Y. Technical details are in [docs/HARDWARE.md](docs/HARDWARE.md).

## What the system does
**Play**
- Runs games for 23 systems (listed below) and **ports**, programs built for the console that need no emulator ([how to make one](docs/PORTS.md)).
- Home shows the latest games; **A** starts a new game and **X** continues where you left off.
- Favorites, collections, play time, and sorting by name, most played or recent. Games are shown as a list or as a grid of covers.

**Save**
- Automatically saves your place when you exit a game, and keeps the previous save if the new one turns out damaged. DS, PSP and Dreamcast only save with SELECT + R1 or with the game's own save.
- Each manual save goes to a new slot, with a picture. The Saves tab shows them all.

**Organize**
- L2/R2 on a game or system opens the options to label its compatibility and hide it. Nintendo 64, DS, PSP and Dreamcast come marked as Experimental, except for a few games.

**Copy games and covers**
- Over the USB cable (the console shows up on the computer as "M27"), with the card in a reader (exFAT) or over Wi-Fi, from a browser.
- Downloads covers and background art from the LaunchBox Games Database, based on the game's file name.
- Internet comes from a USB Wi-Fi adapter or from an Android phone connected with the USB-C cable ("Ethernet tethering").

**TV and controllers**
- 720p picture and sound on a TV over HDMI; the display switches by itself when you plug in or remove the cable.
- USB controllers on the USB-C port, through a powered hub. Tested: 8BitDo Ultimate 2 Wireless and two generic controllers, one SNES-style and one NES-style.

**Customize**
- Portuguese, English and Spanish, several themes, brightness, volume, stick lights and a screen that turns off by itself.

### Systems
| Maker | Systems |
|---|---|
| Nintendo | NES, Super Nintendo, Game Boy, Game Boy Color, Game Boy Advance, Nintendo 64, DS |
| Sega | Master System, Mega Drive, Game Gear, Sega CD, 32X, Dreamcast |
| Sony | PlayStation, PSP |
| SNK | Neo Geo, Neo Geo Pocket |
| Others | Atari 2600, Atari 7800, PC Engine, WonderSwan, arcade (FBNeo and MAME) |

Systems up to the PlayStation run best. Nintendo 64 gets close to normal speed, with slight sound stutters. 3D games on DS, Dreamcast games and the more demanding PSP games run slowly.

### In-game shortcuts
| Buttons | Action |
|---|---|
| SELECT + START | exit the game |
| SELECT + R1 | save to a new slot |
| SELECT + L1 | load the newest save |
| SELECT + R2 (hold) | fast forward |
| SELECT + X | in-game menu; the full RetroArch menu is turned on in START › Games |
| SELECT + Y | show frames per second |
| SELECT + volume | screen brightness |

## Install
Use a microSD card of 4 GB or more. **Do not use the console's original card: keep it safe.** Flashing erases everything on the card.

Download `m27-linux-2.2.img.gz` from the [releases page](https://github.com/idelmiro/m27-linux/releases) and choose one of these methods:

### From an Android phone, with EtchDroid
You need a USB card reader connected directly to the phone. EtchDroid does not write to the phone's built-in reader or through a hub.

1. Install [EtchDroid](https://play.google.com/store/apps/details?id=eu.depau.etchdroid).
2. **Decompress the image.** EtchDroid does not open `.gz`: use an app such as ZArchiver to get `m27-linux-2.2.img`, which takes up about 1.4 GB.
3. Put the card in the reader and connect the reader to the phone.
4. In EtchDroid, choose the option to write an image, pick the `.img` file, then the reader, and confirm.
5. Wait for it to write and verify before removing the reader.

### From Windows, with balenaEtcher
It also works on macOS and Linux.

1. Install [balenaEtcher](https://etcher.io/).
2. Put the card in the computer's reader.
3. In **Flash from file**, choose `m27-linux-2.2.img.gz`. There is no need to decompress it.
4. In **Select target**, choose the card and check its size, so you don't erase another disk.
5. Click **Flash!** and wait for it to write and verify. If Windows offers to format the card, cancel.

### From Linux, with `gravar.sh`
Also download `gravar.sh` and `SHA256SUMS` to the same folder. The script checks the image, refuses disks that are not a card in a reader, and reads everything back at the end. Its messages are in Portuguese.

```
lsblk -o NAME,SIZE,TRAN,MODEL
sudo bash gravar.sh m27-linux-2.2.img.gz /dev/sdX --conferir
sudo bash gravar.sh m27-linux-2.2.img.gz /dev/sdX
```

Replace `sdX` with the card's name. The first `gravar.sh` command only checks. The second asks you to type `APAGAR` ("erase") and then writes the card. Wait for `PRONTO` ("done").

### First start
Put the card in the console and turn it on. It asks for the language and creates the games area in the remaining space.

## Adding games
Each system has a folder: `snes`, `gba`, `psx`, `megadrive` and so on. Inside it, `imagens` holds the covers and `fundos` the background art, with the same name as the game.

No games or BIOS files are included: use your own. BIOS files go in the `bios` folder; without `gba_bios.bin`, Game Boy Advance uses another emulator, mGBA.

## If something goes wrong
- **"O sistema não foi encontrado no cartão" (the system was not found on the card):** restart the console. If the message comes back, the system file is missing or damaged: flash the image again.
- **Bad setting in `/jogos/.m27`:** after three failures in a row, the launcher opens without the card's settings.
- **The console does not turn on with the card:** flash the card again on the computer. The original card keeps working as before.

## What was tested
On the console, with a 32 GB card that already had the system and was updated: games and sound on 17 systems, TV, one port, and PSP and Dreamcast saves after power cuts. On that card, all 24 recorded startups using this image's boot files (kernel and ramdisk) opened.

This complete image was also flashed to a new card and tested on the console: installation, copying games, opening some games and restarting, with no problems.

Not tested: Sega CD, 32X, MAME, WonderSwan, Atari 2600 and Atari 7800. Flashing with EtchDroid and balenaEtcher and copying games with Windows or Mac were not tested either.

Also not tested: the card's backup boot partition (`recovery`), which would start this same system; if the console does not turn on, flash the card again.

## The code
| Folder | Contents |
|---|---|
| `launcher/` | the menu (C++ and SDL2) |
| `sistema/` | scripts and settings that go into the system root |
| `programas/` | Wi-Fi transfer, covers, HDMI cable detection, safe game closing, networking over the cable (kernel module), MTP patch |
| `partida/` | boot selector, ramdisk, "Carregando" (loading) message and kernel patch |
| `buildroot/` | root filesystem recipe: RetroArch, emulators, Mesa |
| `ferramentas/` | build and flash the image |
| `emulador/` | card rehearsal in QEMU |

To build it, see [docs/COMPILAR.md](docs/COMPILAR.md). About the device, [docs/HARDWARE.md](docs/HARDWARE.md).

## License
This project's code is under the [MIT](LICENSE) license: use it as you like, keeping the copyright notice. Third-party parts, including the patches for the kernel, RetroArch and the emulators, follow their own licenses: see [docs/LICENCAS.md](docs/LICENCAS.md). **Some emulators included in the image forbid commercial use.** Independent project, not affiliated with the console's manufacturer.
