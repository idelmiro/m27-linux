# Ports

Um port é um programa compilado para o console, que não passa pelo RetroArch. Para o launcher mostrá-lo bastam arquivos no cartão.

## Arquivos
```
/jogos/<pasta>/                      o programa e o que ele usa
/jogos/<pasta>/port.env              opcional: variáveis só deste port (shell)
/jogos/ports/<Nome>.port             a entrada na lista
/jogos/ports/imagens/<Nome>.png      opcional: capa
/jogos/ports/fundos/<Nome>.png       opcional: arte de fundo
```
O arquivo `.port` tem duas linhas. Os dois nomes são simples, sem barras:
```
pasta=meujogo
programa=meujogo
```
Quem abre é o `m27-port`: ele entra na pasta, lê o `port.env` e executa o programa, sem argumentos.

## O que o programa recebe
| Variável | Valor |
|---|---|
| `HOME` | a pasta do port |
| `SDL_VIDEODRIVER` | `kmsdrm` |
| `M27_GIRO` | `1` no console (girar a imagem 90° no sentido horário), `0` na TV |
| `SDL_GAMECONTROLLERCONFIG` | os botões do console |
| `ALSA_CONFIG_PATH` | na TV, o som pela HDMI |

O processo aparece com o nome `retroarch`, porque é assim que o sistema sabe que há um jogo aberto.

## O que o programa precisa respeitar
- **Compilação:** ARMv7, `-mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard`, glibc até 2.44.
- **Vídeo:** KMS/DRM, sem X11 nem Wayland, OpenGL ES 2.0. O painel é em pé, 600x1024, e a SDL não gira a imagem sozinha.
- **Som:** ALSA.
- **Sair:** SELECT + START deve fechar o programa com código 0. Segurando 5 segundos, o launcher pede para fechar e depois fecha à força.
- **Arquivos:** gravar só na própria pasta. O cartão é exFAT: sem atalhos simbólicos e sem diferença entre maiúsculas e minúsculas.
- **Memória:** 512 MB no total.
- **Relógio:** o console liga em 1970.
- **Botões:** a alavanca direita usa os mesmos fios de Y, B, A e X, e a esquerda é digital. Não há L3 nem R3.

Se não abrir, a causa está em `/run/m27/launcher.log`.

## Vindo da 1.9
O port do reVC usava um `launcher.env`, chamado por uma linha em `/jogos/.m27/m27.env`. Na 2.0 essa linha não é mais precisa: apague-a, troque `.revc` por `.port` e ponha as variáveis do jogo no `port.env`.
