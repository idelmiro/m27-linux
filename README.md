# M27 Linux

Sistema Linux de jogos para o console portátil **SJGAM M27** (RK3188, placa R10-V2.3, 512 MB). Ele roda inteiro do cartão microSD: kernel 7.4, RetroArch com 19 emuladores e um launcher próprio, em português, inglês e espanhol.

![Lista de sistemas e preparo do cartão](docs/telas.png)

## O que tem
- Jogos de 23 sistemas, do Atari 2600 ao Dreamcast, e **ports**: programas feitos para o console, sem emulador ([como fazer um](docs/PORTS.md)).
- Saves automáticos, capas e artes de fundo, favoritos, coleções e tempo de jogo.
- Cópia de jogos pelo cabo USB, pelo leitor de cartão (exFAT) ou por Wi-Fi, com adaptador USB.
- Internet de um celular Android pelo cabo USB-C ("Tethering por Ethernet"), para baixar capas sem adaptador Wi-Fi.
- TV pela HDMI e controles USB.

Não vêm jogos nem BIOS. Use os seus.

## Instalar
Use um cartão microSD de 4 GB ou mais e um computador com Linux. **Não use o cartão original do console: guarde-o.** A gravação apaga tudo o que houver no cartão.

```
lsblk -o NAME,SIZE,TRAN,MODEL
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX --conferir
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX
```
Ponha o cartão no console e ligue. Ele pergunta o idioma e cria a área de jogos no espaço que sobra.

**Já tem a versão 1.6 a 1.9?** Com o console ligado no cabo, `bash atualizar.sh PASTA` troca só o sistema. Jogos, saves e ajustes ficam.

## Se algo der errado
- **"O sistema não foi encontrado no cartão":** o arquivo do sistema falta ou está estragado. Grave a imagem de novo.
- **Ajuste ruim em `/jogos/.m27`:** depois de três falhas seguidas, o launcher abre sem os ajustes do cartão.
- **O console não liga com o cartão:** grave o cartão de novo no computador. O cartão original continua funcionando como antes.

## O código
| Pasta | Conteúdo |
|---|---|
| `launcher/` | o menu (C++ e SDL2) |
| `sistema/` | scripts e ajustes que vão para a raiz do sistema |
| `programas/` | envio por Wi-Fi, capas, aviso do cabo HDMI, rede pelo cabo (módulo do kernel), remendo do MTP |
| `partida/` | seletor de partida, ramdisk, mensagem "Carregando" e remendo do kernel |
| `buildroot/` | receita da raiz: RetroArch, emuladores, Mesa |
| `ferramentas/` | montar, gravar e atualizar |
| `emulador/` | ensaio do cartão no QEMU |

Para compilar, veja [docs/COMPILAR.md](docs/COMPILAR.md). Sobre o aparelho, [docs/HARDWARE.md](docs/HARDWARE.md). Mudanças, [CHANGELOG.md](CHANGELOG.md).

## Licença
GPL-3.0, menos o remendo do kernel, que é GPL-2.0. As partes de terceiros estão em [docs/LICENCAS.md](docs/LICENCAS.md); **alguns emuladores proíbem uso comercial**. Projeto independente, sem ligação com o fabricante do console.
