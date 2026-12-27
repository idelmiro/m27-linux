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

Baixe da página de versões, para a mesma pasta, `m27-linux-2.0.img.gz`, `gravar.sh` e `SHA256SUMS`.

```
lsblk -o NAME,SIZE,TRAN,MODEL
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX --conferir
sudo bash gravar.sh m27-linux-2.0.img.gz /dev/sdX
```
Ponha o cartão no console e ligue. Ele pergunta o idioma e cria a área de jogos no espaço que sobra.

**Já tem a versão 1.6 a 1.9?** Baixe para uma pasta `atualizar.sh`, `kernel.img`, `boot.img`, `recovery.img` e `m27-jogos-2.0.sqfs`. Com o console ligado no cabo e o `adb` instalado, `bash atualizar.sh PASTA` troca a partida e o sistema. Jogos, saves e ajustes ficam. Este caminho foi ensaiado só no computador; tenha a imagem completa à mão.

## Se algo der errado
- **"O sistema não foi encontrado no cartão":** o arquivo do sistema falta ou está estragado. Grave a imagem de novo.
- **Ajuste ruim em `/jogos/.m27`:** depois de três falhas seguidas, o launcher abre sem os ajustes do cartão.
- **O console não liga com o cartão:** grave o cartão de novo no computador. O cartão original continua funcionando como antes.

## O que foi testado
No console, com um cartão de 16 GB: instalação do zero, jogos, som, TV, ports, reinício e capas pela internet do celular (só com um Motorola Edge 30 Neo). Envio de jogos por Wi-Fi e capas pelo Wi-Fi foram testados na 1.8 e na 1.9. Não foram testados no console o modo de recuperação, o `atualizar.sh` e "Receber jogos" pela rede do celular; no computador, nenhum teste foi feito com Windows ou Mac.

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
O código deste projeto está sob a licença [MIT](LICENSE): use como quiser, mantendo o aviso de autoria. As partes de terceiros, inclusive os remendos do kernel, do RetroArch e dos emuladores, seguem as licenças delas: veja [docs/LICENCAS.md](docs/LICENCAS.md). **Alguns emuladores que vão na imagem proíbem uso comercial.** Projeto independente, sem ligação com o fabricante do console.
