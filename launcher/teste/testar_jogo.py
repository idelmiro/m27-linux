"""Abre um jogo no launcher com um RetroArch de mentira e confere a volta.
Uso, dentro de codigo/ e depois de teste/montar.py:  python3 teste/testar_jogo.py pc|arm normal|falha|travado
A versão arm roda no qemu-arm-static."""
import os, shutil, struct, subprocess, sys, tempfile, time
alvo, modo = sys.argv[1:3]
aqui = os.path.dirname(os.path.abspath(__file__))
raiz = tempfile.mkdtemp(prefix='m27-')
W = raiz + '/raiz'
shutil.copytree(aqui + '/raiz', W)
for n in ('recentes', 'tempo'):
    p = f'{W}/jogos/.m27/{n}'
    s = open(p).read().replace(aqui + '/raiz', W)
    open(p, 'w').write(s)
open(W + '/jogos/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ninicio_destaque=1\ntema=0\n')
fifo = raiz + '/botoes'
os.mkfifo(fifo)
f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK)
env = dict(os.environ, MODO=modo, M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-mentira.sh', M27_RA_LOG=raiz + '/ra.log', SDL_VIDEODRIVER='offscreen',
           M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc', M27_NUCLEOS=W + '/nucleos', M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_SOM='/nada',
           M27_GUARDA=os.path.abspath(aqui + '/../../programas/m27-guarda/build/m27-guarda-pc'), M27_QUEDA=os.path.abspath(aqui + '/../../sistema/usr/sbin/m27-queda'))
qemu = ['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf'] if alvo == 'arm' else []
p = subprocess.Popen(qemu + [f'{aqui}/../build/{alvo}/m27-launcher'], env=env, stderr=open(raiz + '/log', 'w'))
def tecla(c, v): os.write(f, struct.pack('<iiHHi' if alvo == 'arm' else '<qqHHi', 0, 0, 1, c, v))
def jogo(): return bool(subprocess.run("for g in $(pgrep -P %d); do pgrep -P $g -x sleep; done" % p.pid, shell=True, capture_output=True).stdout)
erros = []
def espero(o_que, certo):
    print('ok   ' if certo else 'ERRO ', o_que, flush=True)
    if not certo: erros.append(o_que)
try:
    time.sleep(4)
    tecla(0x130, 1); time.sleep(.1); tecla(0x130, 0); time.sleep(2.5)
    if modo == 'falha': espero('jogo com erro nao fica aberto', not jogo())
    else: espero('jogo aberto', jogo())
    if modo == 'travado':
        tecla(0x13a, 1); tecla(0x13b, 1)
        time.sleep(3.5); espero('segurar 3,5 s nao fecha', jogo())
        time.sleep(12); espero('15,5 s: pediu aos 5 e ainda espera o save', jogo())
        time.sleep(6.5); espero('22 s: passou o prazo de 15 e fechou a forca', not jogo())
        tecla(0x13a, 0); tecla(0x13b, 0)
    else: time.sleep(6)
    time.sleep(2)
    espero('jogo fechado', not jogo())
    espero('launcher continua vivo', p.poll() is None)
    log = open(raiz + '/log').read()
    espero('tela e botoes voltaram', log.count('lendo direto do kernel') == 2)
    t = int(open(W + '/jogos/.m27/tempo').read().split('\t')[0]) - 1440000
    espero(f'tempo de jogo somado: {t} ms', t == 0 if modo == 'falha' else t > 5000)
finally:
    p.kill()
    shutil.rmtree(raiz)
sys.exit(bool(erros))
