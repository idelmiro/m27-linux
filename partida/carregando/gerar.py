#!/usr/bin/env python3
"""gerar.py FONTE.ttf >letra.h: desenha as mensagens com a letra do launcher e grava as transparências, 4 bits por ponto."""
import sys
from PIL import Image, ImageDraw, ImageFont
AVISO = ["O sistema não foi encontrado no cartão.", "The system was not found on the card.", "No se encontró el sistema en la tarjeta."]
def desenhar(linhas, tam, passo, base):
    f = ImageFont.truetype(sys.argv[1], tam); w = max(int(f.getlength(l)) for l in linhas) + 2; w += w & 1; h = passo * len(linhas)
    im = Image.new('L', (w, h)); d = ImageDraw.Draw(im)
    for i, l in enumerate(linhas): d.text(((w - f.getlength(l)) / 2 if len(linhas) > 1 else 0, base + i * passo), l, font=f, fill=255, anchor='ls')
    p = im.tobytes(); return w, h, [(p[i] >> 4) | (p[i + 1] >> 4) << 4 for i in range(0, len(p), 2)]
r = 10; pt = Image.new('L', (r * 8, r * 8)); ImageDraw.Draw(pt).ellipse((0, 0, r * 8 - 1, r * 8 - 1), fill=255); pt = pt.resize((r, r), Image.LANCZOS).tobytes()
c, e = desenhar(['Carregando'], 44, 56, 42), desenhar(AVISO, 30, 52, 36)
v = lambda n, d: f'static const unsigned char {n}[] = {{{",".join(map(str, d))}}};'
print(f'enum {{ LL = {c[0]}, LA = {c[1]}, EL = {e[0]}, EA = {e[1]}, PT = {r} }};', v('letra', c[2]), v('erro', e[2]), v('ponto', pt), sep='\n')
