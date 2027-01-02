"""Volume e brilho: uma gravação ao soltar, e o valor no cartão ao abrir um jogo, desligar e reiniciar. ARM por qemu, botões por FIFO.
Uso, depois de montar.py e do m27-guarda-pc:  python3 teste/testar_ajustes.py [caso...]   (LANCADOR=outro binário, para comparar)"""
import os, shutil, signal, struct, subprocess, sys, tempfile, threading, time
aqui = os.path.dirname(os.path.abspath(__file__)); P = os.path.abspath(aqui + '/../..')
VMAIS, VMENOS, SEL, START, A, B, CIMA, BAIXO, DIR = 115, 114, 0x13a, 0x13b, 0x130, 0x131, 0x220, 0x221, 0x223
class M:
    def __init__(m, destaque=0):
        m.raiz = tempfile.mkdtemp(prefix='m27-'); m.W = W = m.raiz + '/raiz'; shutil.copytree(aqui + '/raiz', W)
        for n in ('recentes', 'tempo'): p = f'{W}/jogos/.m27/{n}'; t = open(p).read().replace(aqui + '/raiz', W); open(p, 'w').write(t)
        open(W + '/jogos/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ntema=0\n'); open(W + '/jogos/.m27/ajustes', 'w').write('45 60 0 1\n')
        fifo = m.raiz + '/botoes'; os.mkfifo(fifo); m.f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK)
        env = dict(os.environ, MODO='normal', M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-mentira.sh', M27_RA_LOG=m.raiz + '/ra.log', SDL_VIDEODRIVER='offscreen', M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc',
                   M27_NUCLEOS=W + '/nucleos', M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_SOM='/nada', M27_GUARDA=P + '/programas/m27-guarda/build/m27-guarda-pc', M27_QUEDA=P + '/sistema/usr/sbin/m27-queda')
        m.p = subprocess.Popen(['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf', os.environ.get('LANCADOR', aqui + '/../build/arm/m27-launcher')], env=env, stderr=open(m.raiz + '/log', 'w'), start_new_session=True)
        m.n = 0; m.vivo = True; m.t = threading.Thread(target=m.vigia); m.t.start(); time.sleep(4); m.n = 0
    def vigia(m):   # cada gravação troca o arquivo por outro: conta os arquivos diferentes
        antes = None
        while m.vivo:
            try: i = os.stat(m.W + '/jogos/.m27/ajustes'); i = (i.st_ino, i.st_mtime_ns)
            except OSError: continue
            if antes and i != antes: m.n += 1
            antes = i; time.sleep(.001)
    def t_(m, c, v): os.write(m.f, struct.pack('<iiHHi', 0, 0, 1, c, v))
    def toque(m, c, s=.1): m.t_(c, 1); time.sleep(s); m.t_(c, 0); time.sleep(.2)
    def aj(m): return open(m.W + '/jogos/.m27/ajustes').read().split()
    def fim(m): m.vivo = False; m.t.join(); m.p.poll() is None and os.killpg(m.p.pid, signal.SIGKILL); m.p.wait(); shutil.rmtree(m.raiz)
def segurar(m):
    m.t_(VMAIS, 1); time.sleep(2); durante = m.n; m.t_(VMAIS, 0); time.sleep(.5)
    return durante == 0 and m.n == 1 and int(m.aj()[0]) > 60, (durante, m.n, m.aj())
def brilho(m):
    m.t_(SEL, 1); time.sleep(.1)
    for _ in range(2): m.toque(VMAIS)
    m.t_(SEL, 0); time.sleep(.4)
    return m.n == 2 and m.aj()[1] == '80', (m.n, m.aj())
def nada(m):
    for _ in range(4): m.toque(DIR)
    return m.n == 0, m.n
def abrir(m):   # A com o volume ainda apertado: o valor já está no cartão quando o jogo abre
    m.t_(VMAIS, 1); time.sleep(1); antes = m.n; m.t_(A, 1); time.sleep(.1); m.t_(A, 0); time.sleep(1.5); v = m.aj()
    return m.n >= 1 and int(v[0]) > 50, (antes, m.n, v)
def no_jogo(m):
    m.toque(A); time.sleep(2); n = m.n; m.t_(VMAIS, 1); time.sleep(.5); d = m.n - n; m.t_(VMAIS, 0); time.sleep(.5)
    return d == 0 and m.n - n == 1 and m.aj()[0] == '50', (d, m.n - n, m.aj())
def sair(m):    # o m27-fim pede para o launcher sair com o botão ainda apertado
    m.t_(VMENOS, 1); time.sleep(1); n = m.n
    q = subprocess.run(['pgrep', '-P', str(m.p.pid)], capture_output=True, text=True).stdout.split(); os.kill(m.p.pid, signal.SIGTERM); m.p.wait(10); time.sleep(.1)
    return n == 0 and m.n == 1 and int(m.aj()[0]) < 40, (n, m.n, m.aj())
def falha(m):   # o cartão recusa: ao soltar outro botão, tenta de novo
    d = m.W + '/jogos/.m27'; os.chmod(d, 0o555); m.toque(VMAIS); ruim = m.aj()[0]; os.chmod(d, 0o755); m.toque(DIR); time.sleep(.3)
    return ruim == '45' and m.aj()[0] == '50', (ruim, m.aj())
def menu(m):    # START, volume pela seta segurada: também uma gravação só
    m.toque(START); m.t_(DIR, 1); time.sleep(1.5); d = m.n; m.t_(DIR, 0); time.sleep(.4)
    return d == 0 and m.n == 1 and int(m.aj()[0]) > 60, (d, m.n, m.aj())
def desligar(m):   # Desligar confirmado com o volume ainda apertado: o valor vai antes da área de jogos fechar
    m.toque(START); m.toque(CIMA); m.toque(A); m.toque(CIMA); m.toque(A); m.t_(VMAIS, 1); time.sleep(.2); n = m.n; m.t_(A, 1); time.sleep(.8); v = m.aj(); log = open(m.raiz + '/log').read()
    return n == 0 and m.n >= 1 and v[0] == '50' and 'so leitura' in log, (n, m.n, v, 'pediu para fechar a area' if 'so leitura' in log else 'NAO DESLIGOU')
CASOS = dict(menu=menu, desligar=desligar, segurar=segurar, brilho=brilho, nada=nada, abrir=abrir, no_jogo=no_jogo, sair=sair, falha=falha)
certos = 0
def um(c):
    global certos
    m = M()
    try: ok, v = CASOS[c](m)
    except Exception as e: ok, v = False, repr(e)
    finally: m.fim()
    print('ok   ' if ok else 'ERRO ', c, v, flush=True); certos += bool(ok)
ts = [threading.Thread(target=um, args=(c,)) for c in (sys.argv[1:] or CASOS)]
for t in ts: t.start()
for t in ts: t.join()
print('casos:', len(ts), 'certos:', certos, 'falhas:', len(ts) - certos); sys.exit(certos != len(ts))
