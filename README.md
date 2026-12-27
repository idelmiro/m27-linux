# M27 Linux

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
- Guarda sozinho o ponto em que você saiu do jogo. DS, PSP e Dreamcast só guardam com SELECT + R1.
- Cada save manual vai para um espaço novo, com foto. A aba Salvos mostra todos.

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
| SELECT + X | menu do RetroArch |
| SELECT + Y | mostrar os quadros por segundo |
| SELECT + volume | brilho da tela |

## Instalar
Use um cartão microSD de 4 GB ou mais. **Não use o cartão original do console: guarde-o.** A gravação apaga tudo o que houver no cartão.

Baixe `m27-linux-2.0.img.gz` da [página de versões](https://github.com/idelmiro/m27-linux/releases) e escolha um dos caminhos:

### Pelo celular Android, com o EtchDroid
Precisa de um leitor de cartão USB ligado direto ao celular. O EtchDroid não grava no leitor interno do aparelho nem por hub.

1. Instale o [EtchDroid](https://play.google.com/store/apps/details?id=eu.depau.etchdroid).
2. **Descompacte a imagem.** O EtchDroid não abre `.gz`: use um aplicativo como o ZArchiver para obter `m27-linux-2.0.img`, que ocupa cerca de 1,4 GB.
3. Ponha o cartão no leitor e ligue o leitor ao celular.
4. No EtchDroid, toque em **Escrever imagem**, escolha o arquivo `.img`, depois o leitor, e confirme.
5. Espere ele gravar e conferir antes de tirar o leitor.

### Pelo Windows, com o balenaEtcher
Serve também no macOS e no Linux.

1. Instale o [balenaEtcher](https://etcher.io/).
2. Ponha o cartão no leitor do computador.
3. Em **Flash from file**, escolha `m27-linux-2.0.img.gz`. Não precisa descompactar.
4. Em **Select target**, escolha o cartão e confira o tamanho dele, para não apagar outro disco.
5. Clique em **Flash!** e espere gravar e conferir. Se o Windows oferecer formatar o cartão, cancele.

### Pelo Linux, com o `gravar.sh`
Baixe também `gravar.sh` e `SHA256SUMS`, para a mesma pasta. O script confere a imagem, recusa discos que não sejam um cartão em leitor e lê tudo de volta no fim.

```
lsblk -o NAME,SIZE,TRAN,MODEL
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX --conferir
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX
```

### Primeira vez no console
Ponha o cartão no console e ligue. Ele pergunta o idioma e cria a área de jogos no espaço que sobra.

## Pôr os jogos
Cada sistema tem uma pasta: `snes`, `gba`, `psx`, `megadrive` e assim por diante. Dentro dela, `imagens` guarda as capas e `fundos` as artes de fundo, com o mesmo nome do jogo.

Não vêm jogos nem BIOS: use os seus. As BIOS vão na pasta `bios`; sem `gba_bios.bin`, o Game Boy Advance usa outro emulador, o mGBA.

## Se algo der errado
- **"O sistema não foi encontrado no cartão":** o arquivo do sistema falta ou está estragado. Grave a imagem de novo.
- **Ajuste ruim em `/jogos/.m27`:** depois de três falhas seguidas, o launcher abre sem os ajustes do cartão.
- **O console não liga com o cartão:** grave o cartão de novo no computador. O cartão original continua funcionando como antes.

## O que foi testado
No console, com um cartão de 16 GB: instalação do zero, jogos, som, TV, ports, reinício e capas pela internet do celular (só com um Motorola Edge 30 Neo). Envio de jogos e capas por Wi-Fi foram testados no console durante o desenvolvimento, não nesta imagem final. Não foram testados no console o modo de recuperação e "Receber jogos" pela rede do celular. A gravação foi testada com o `gravar.sh`; com o EtchDroid e o balenaEtcher, ainda não. A cópia de jogos não foi testada com Windows ou Mac.

## O código
| Pasta | Conteúdo |
|---|---|
| `launcher/` | o menu (C++ e SDL2) |
| `sistema/` | scripts e ajustes que vão para a raiz do sistema |
| `programas/` | envio por Wi-Fi, capas, aviso do cabo HDMI, rede pelo cabo (módulo do kernel), remendo do MTP |
| `partida/` | seletor de partida, ramdisk, mensagem "Carregando" e remendo do kernel |
| `buildroot/` | receita da raiz: RetroArch, emuladores, Mesa |
| `ferramentas/` | montar e gravar a imagem |
| `emulador/` | ensaio do cartão no QEMU |

Para compilar, veja [docs/COMPILAR.md](docs/COMPILAR.md). Sobre o aparelho, [docs/HARDWARE.md](docs/HARDWARE.md).

## Licença
O código deste projeto está sob a licença [MIT](LICENSE): use como quiser, mantendo o aviso de autoria. As partes de terceiros, inclusive os remendos do kernel, do RetroArch e dos emuladores, seguem as licenças delas: veja [docs/LICENCAS.md](docs/LICENCAS.md). **Alguns emuladores que vão na imagem proíbem uso comercial.** Projeto independente, sem ligação com o fabricante do console.
