#!/usr/bin/env python3
"""Desenha dados/sistemas/PORTS.png: uma janela de programa com o sinal de abrir, no estilo dos outros ícones."""
import os, sys
from PIL import Image, ImageDraw
K = 4; im = Image.new('L', (256 * K, 256 * K)); d = ImageDraw.Draw(im); e = lambda *v: [x * K for x in v]
d.rounded_rectangle(e(20, 36, 236, 220), 20 * K, fill=255)
d.rectangle(e(36, 80, 220, 86), fill=0)
for x in (44, 66, 88): d.ellipse(e(x - 7, 51, x + 7, 65), fill=0)
d.polygon(e(100, 106, 100, 198, 176, 152), fill=0)
a = im.resize((256, 256), Image.LANCZOS)
o = Image.new('LA', a.size, 255); o.putalpha(a)
o.save(sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '../dados/sistemas/PORTS.png'))
