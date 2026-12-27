# O aparelho

SJGAM M27, placa R10-V2.3.

| Parte | O que é |
|---|---|
| Processador | Rockchip RK3188, 4 núcleos Cortex-A9; o sistema limita a 1008 MHz |
| Memória | 512 MB |
| GPU | Mali-400 (driver `lima`, OpenGL ES 2.0) |
| Tela | 600x1024, em pé, ligada pelo RK616 |
| Som e HDMI | RK616 |
| Bateria | íon de lítio, 3,7 V, 3000 mAh na etiqueta |
| USB-C | cabo para o computador ou, com hub alimentado, controles e Wi-Fi |

A alavanca direita está nos mesmos fios de Y, B, A e X: nenhum programa consegue separar os dois.

## O cartão
| Setor | Conteúdo |
|---|---|
| 64 | carregador Rockchip |
| 8192 | `parameter`, a tabela de partições |
| 24576 | `kernel`: seletor, Linux 7.4 com o ramdisk e o device tree |
| 49152 | `boot`: ramdisk vazio, só para o carregador ter o que ler; com menos de 2 KB ele trava antes de ligar qualquer coisa |
| 81920 | `recovery`: o mesmo Linux, no formato que o carregador espera |
| 1597440 | sistema (ext4, só leitura), com `m27-jogos.sqfs` |
| 2646016 | jogos (exFAT), criada na primeira partida |

O carregador ignora a linha de comando e o ramdisk ao abrir o Linux 7.4: tudo está dentro da imagem do kernel. O Wi-Fi e os outros módulos ficam no `m27-jogos.sqfs`.
