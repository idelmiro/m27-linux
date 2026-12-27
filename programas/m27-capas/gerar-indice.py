#!/usr/bin/env python3
"""Gera o índice de capas e artes a partir do Metadata.zip do LaunchBox Games Database.
   gerar-indice.py Metadata.zip PASTA_DE_SAIDA
Um arquivo por sistema, uma linha por jogo, campos separados por TAB:
   nomes (separados por |) · capas EUA · capas Japão · capas Europa · capas de outras regiões · artes · fotos do jogo
Fliperama: arcade.nomes liga o nome curto do arquivo (kof98) ao título."""
import collections, os, re, sys, zipfile
import xml.etree.ElementTree as E
SIS = {
 'nes': ['Nintendo Entertainment System', 'Nintendo Famicom Disk System'], 'snes': ['Super Nintendo Entertainment System', 'Nintendo Satellaview'],
 'gb': ['Nintendo Game Boy'], 'gbc': ['Nintendo Game Boy Color', 'Nintendo Game Boy'], 'gba': ['Nintendo Game Boy Advance'],
 'megadrive': ['Sega Genesis'], 'mastersystem': ['Sega Master System', 'Sega SG-1000'], 'gamegear': ['Sega Game Gear'], 'segacd': ['Sega CD'], 'sega32x': ['Sega 32X'],
 'psx': ['Sony Playstation'], 'n64': ['Nintendo 64'], 'nds': ['Nintendo DS'], 'psp': ['Sony PSP', 'Sony PSP Minis'], 'dreamcast': ['Sega Dreamcast'],
 'pcengine': ['NEC TurboGrafx-16', 'NEC TurboGrafx-CD', 'PC Engine SuperGrafx'], 'arcade': ['Arcade', 'SNK Neo Geo MVS', 'SNK Neo Geo AES', 'Sega Naomi', 'Sammy Atomiswave'],
 'ngp': ['SNK Neo Geo Pocket Color', 'SNK Neo Geo Pocket'], 'wonderswan': ['WonderSwan Color', 'WonderSwan'], 'atari2600': ['Atari 2600'], 'atari7800': ['Atari 7800'],
}
REG = {'United States': 0, 'North America': 0, 'Canada': 0, 'Brazil': 0, 'World': 0, None: 0, 'Japan': 1, 'Asia': 1, 'Korea': 1, 'China': 1, 'Hong Kong': 1, 'Taiwan': 1}
EUROPA = {'Europe', 'United Kingdom', 'France', 'Germany', 'Spain', 'Italy', 'Australia', 'Oceania', 'The Netherlands', 'Sweden', 'Norway', 'Finland', 'Denmark', 'Portugal', 'Greece'}
CAPAS = {'Box - Front': 0, 'Fanart - Box - Front': 2, 'Box - Front - Reconstructed': 1, 'Advertisement Flyer - Front': 3, 'Arcade - Marquee': 5, 'Cart - Front': 4}
ARTES = {'Fanart - Background': 0}
FOTOS = {'Screenshot - Gameplay': 0, 'Screenshot - Game Title': 1}

def elementos(z, arq, quais):
    raiz = None
    for ev, e in E.iterparse(z.open(arq), events=('start', 'end')):
        if raiz is None: raiz = e
        elif ev == 'end' and e.tag in quais:
            yield e.tag, {c.tag: c.text for c in e}
            raiz.clear()
limpo = lambda s: re.sub(r'[\t\n|]+', ' ', s or '').strip()

def main(zipf, saida):
    z = zipfile.ZipFile(zipf); os.makedirs(saida, exist_ok=True)
    plats = {p for l in SIS.values() for p in l}
    jogos, img = {}, collections.defaultdict(list)
    for tag, d in elementos(z, 'Metadata.xml', ('Game', 'GameImage', 'GameAlternateName')):
        i = d.get('DatabaseID')
        if tag == 'Game':
            if d.get('Platform') in plats: jogos[i] = (d['Platform'], [limpo(d.get('Name'))])
        elif tag == 'GameImage':
            if d.get('Type') in CAPAS or d.get('Type') in ARTES or d.get('Type') in FOTOS: img[i].append((d['Type'], d.get('Region'), d.get('FileName')))
        elif i in jogos and d.get('AlternateName'): jogos[i][1].append(limpo(d['AlternateName']))
    total = 0
    for pasta, ps in SIS.items():
        linhas = []
        for p in ps:
            for i, (q, nomes) in jogos.items():
                if q != p: continue
                c = [[], [], [], []]; a = []; f = []
                for t, r, n in img.get(i, []):
                    if not re.fullmatch(r'[\w.-]+\.(jpg|jpeg|png)', n or '', re.I): continue
                    if t in CAPAS: c[REG[r] if r in REG else 2 if r in EUROPA else 3].append((CAPAS[t], n))
                    elif t in ARTES: a.append((r == 'Japan', n))
                    else: f.append((FOTOS[t], n))
                junta = lambda l, k: ' '.join(n for _, n in sorted(l, key=lambda x: x[0])[:k])
                campos = [junta(x, 2) for x in c] + [junta(a, 3), junta(f, 2)]
                if any(campos): linhas.append('|'.join(dict.fromkeys(nomes)) + '\t' + '\t'.join(campos))
        open(f'{saida}/{pasta}.lista', 'w', encoding='utf-8').write('\n'.join(linhas) + '\n'); total += len(linhas)
    with open(f'{saida}/arcade.nomes', 'w', encoding='utf-8') as o:
        for _, d in elementos(z, 'Mame.xml', ('MameFile',)):
            if d.get('IsMechanical') != 'true' and d.get('FileName') and d.get('Name'): o.write(f"{d['FileName']}\t{limpo(d['Name'])}\t{d.get('CloneOf') or ''}\n")
    print(total, 'jogos')
main(*sys.argv[1:])
