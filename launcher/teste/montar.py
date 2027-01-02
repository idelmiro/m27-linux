# Cria em teste/raiz um cartão de mentira (jogos vazios, capas, saves e bateria) para abrir o launcher no PC. Precisa do Pillow.
import os,shutil,sys
from PIL import Image
R=os.path.join(os.path.dirname(os.path.abspath(__file__)), 'raiz'); shutil.rmtree(R,ignore_errors=True)
J=R+'/jogos'; C=R+'/etc'; N=R+'/nucleos'; SY=R+'/sys'
os.makedirs(C+'/nucleos'); os.makedirs(N)
CONF='''nes|NES|Nintendo|c0392b|fceumm|nes,fds,unf,unif,zip,7z
snes|SNES|Super Nintendo|6c5bb5|snes9x2005_plus|sfc,smc,fig,swc,zip,7z
gb|GB|Game Boy|6f8a3c|gambatte|gb,zip,7z
gbc|GBC|Game Boy Color|2f9e8f|gambatte|gbc,gb,zip,7z
gba|GBA|Game Boy Advance|3b55c4|gpsp|gba,zip,7z
megadrive|MD|Mega Drive|2b6fb3|picodrive|md,gen,bin,smd,zip,7z
segacd|CD|Sega CD|34557f|genesis_plus_gx|cue,chd,m3u
psx|PS1|PlayStation|5f6b7a|pcsx_rearmed|cue,chd,pbp,m3u,iso,exe
n64|N64|Nintendo 64|2e8b57|parallel_n64|z64,n64,v64,zip
nds|NDS|Nintendo DS|8f959e|desmume|nds
psp|PSP|PSP|46657f|ppsspp|iso,cso,chd,pbp,prx
dreamcast|DC|Dreamcast|d9772b|flycast|chd,cdi,gdi,cue,m3u,elf
neogeo|NG|Neo Geo|b58a1e|fbneo|zip,7z
ports|PORT|Ports|d9468f|port|port
ports|PORT|Ports|d9468f|revc|revc
'''
open(C+'/sistemas.conf','w').write('# x\n'+CONF)
for n in 'fceumm snes9x2005_plus gambatte gpsp mgba picodrive genesis_plus_gx pcsx_rearmed parallel_n64 desmume ppsspp flycast fbneo'.split(): open(f'{N}/{n}_libretro.so','w').close()
for n in 'desmume ppsspp flycast'.split(): open(f'{C}/nucleos/{n}.cfg','w').write('savestate_auto_save = "false"\nsavestate_auto_load = "false"\n')
open(C+'/retroarch.cfg','w').close(); open(C+'/tela-95.cfg','w').close()
JG={'gba':['Golden Sun (USA, Europe).gba','Advance Wars (USA).gba','Alien Hominid (Europe) (En,Fr,De,Es,It).gba','Astro Boy - Omega Factor (USA) (En,Ja,Fr,De,Es,It).gba',"Baldur's Gate - Dark Alliance (USA).gba",'Boktai - The Sun Is in Your Hand (USA).gba','Breath of Fire II Português (BR).gba','Castlevania - Aria of Sorrow (USA).gba','CIMA - The Enemy (USA).gba']+[f'Zz Jogo de teste {i:02d}.gba' for i in range(45)],
'snes':['Legend of Zelda, The - A Link to the Past (USA).sfc','Chrono Trigger (USA).sfc','Zelda Parallel.smc'],'nes':['Fire Emblem Gaiden (T).nes','Castlevania (USA).nes','Contra.nes'],'gb':["Adventure Island (USA, Europe).gb","Kirby's Dream Land (USA, Europe).gb"],
'n64':['Paper Mario.n64','Bangai-O (Japan).z64.z64',"Yoshi's Story (USA) (En,Ja).z64"],'nds':['Castlevania DS.nds'],'psx':['Crash.cue','Crash.bin','Um/Disco.cue'],'dreamcast':['Crazy-Taxi/disc.gdi'],'neogeo':['neogeo.zip','mslug.zip'],'megadrive':['Sonic.md'],'segacd':['Sonic CD.chd'],'psp':['Jogo.iso'],'ports':['Meu Port.port']}
for s,l in JG.items():
    os.makedirs(f'{J}/{s}/imagens',exist_ok=True)
    for g in l: os.makedirs(os.path.dirname(f'{J}/{s}/{g}'),exist_ok=True); open(f'{J}/{s}/{g}','w').close()
a=Image.linear_gradient('L').resize((1024,600)).convert('RGB')  # capas e fotos de exemplo, sem arte de jogo
def cp(sis,nome,box,im=a): im.crop(box).convert('RGB').save(f'{J}/{sis}/imagens/{nome}.png')
cp('gba','Golden Sun (USA, Europe)',(40,97,280,336)); cp('snes','Legend of Zelda, The - A Link to the Past (USA)',(200,416,344,516)); cp('nes','Fire Emblem Gaiden (T)',(379,394,484,538)); cp('gb','Adventure Island (USA, Europe)',(520,394,663,538)); cp('snes','Chrono Trigger (USA)',(680,415,824,517)); cp('nes','Castlevania (USA)',(862,394,962,538))
cp('gba',"Baldur's Gate - Dark Alliance (USA)",(680,141,992,453))
D=J+'/.m27'; os.makedirs(D)
open(D+'/recentes','w').write('\n'.join(f'{J}/{x}' for x in ['gba/Golden Sun (USA, Europe).gba','snes/Legend of Zelda, The - A Link to the Past (USA).sfc','nes/Fire Emblem Gaiden (T).nes','gb/Adventure Island (USA, Europe).gb','snes/Chrono Trigger (USA).sfc','nes/Castlevania (USA).nes','n64/Paper Mario.n64','nds/Sumiu.nds'])+'\n')
open(D+'/tempo','w').write(f'1440000\t9\t{J}/gba/Golden Sun (USA, Europe).gba\n')
open(D+'/ajustes','w').write('10 50 0 1\n')
def st(d,n,l):
    os.makedirs(f'{J}/estados/{d}',exist_ok=True)
    for x in l:
        open(f'{J}/estados/{d}/{n}.state{x}','wb').write(b'RASTATE\1MEM \x10\0\0\0%-16sEND \0\0\0\0' % str(x).encode()); a.crop((600,100,920,340)).save(f'{J}/estados/{d}/{n}.state{x}.png')
st('gba','Golden Sun (USA, Europe)',['.auto',1]); st('snes','Chrono Trigger (USA)',['']+list(range(1,12))); st('n64','Bangai-O (Japan).z64',['.auto']); st('nds','Castlevania DS',[1])
os.makedirs(J+'/colecoes'); open(J+'/colecoes/RPG.txt','w').write('# oi\ngba/Golden Sun (USA, Europe).gba\nSNES/Chrono Trigger (USA).sfc\ngba/nao existe.gba\n'); open(J+'/colecoes/Ação.txt','w').write('nes/Contra.nes\n')
b=SY+'/backlight/backlight'; os.makedirs(b); open(b+'/max_brightness','w').write('10\n'); open(b+'/brightness','w').write('5\n'); open(b+'/bl_power','w').write('0\n')
b=SY+'/power_supply/battery'; os.makedirs(b); open(b+'/capacity','w').write('70\n'); open(b+'/status','w').write('Charging\n')
b=SY+'/leds/alavancas'; os.makedirs(b); open(b+'/brightness','w').write('1\n')
