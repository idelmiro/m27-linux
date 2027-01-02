"""Proteção dos saves e fechamento único, com um RetroArch de mentira. Cada caso é um processo com a sua pasta, todos ao mesmo tempo.
Uso, depois de teste/montar.py e de "make build/m27-guarda-pc" em programas/m27-guarda:  python3 teste/testar_protecao.py pc|arm [caso]"""
import glob, os, shutil, signal, struct, subprocess, sys, tempfile, time
alvo, aqui = sys.argv[1], os.path.dirname(os.path.abspath(__file__))
JOGO = 'gba/Golden Sun (USA, Europe)'
A, X = 0x130, 0x134
def casos():
    # nome: (teclas, o que o jogo faz, como termina, automático, guardado, incompleto)
    #  termina: sai (sozinho), chave (tudo morre), launcher (só ele morre e reabre), pedidos (cinco SIGTERM no guarda)
    G = '.auto'   # o automático que montar.py deixou
    return {
        'a-sai':          (A, 'nada', 'sai', 'saida nada', G, None),
        'x-sai':          (X, 'nada', 'sai', 'saida nada', 'velho', None),
        'a-chave':        (A, 'esperar', 'chave', G, 'velho', None),
        'x-chave':        (X, 'esperar', 'chave', G, 'velho', None),
        'e-chave':        ('E', 'esperar', 'chave', G, 'velho', None),
        'a-launcher':     (A, 'esperar', 'launcher', 'saida esperar', G, None),
        'x-launcher':     (X, 'esperar', 'launcher', 'saida esperar', 'velho', None),
        'e-launcher':     ('E', 'esperar', 'launcher', 'saida esperar', 'velho', None),
        'x-launcher-sem': (X, 'esperar', 'launcher', 'saida esperar', G, None),   # não havia guardado: o de antes fica como tal
        'a-pedidos':      (A, 'esperar', 'pedidos', 'saida esperar', G, None),
        'a-cai':          (A, 'cair', 'sai', G, 'velho', None),
        'a-metade':       (A, 'metade', 'sai', G, 'velho', True),
        'x-metade':       (X, 'metade', 'sai', G, 'velho', True),
        'e-metade':       ('E', 'metade', 'sai', G, 'velho', True),
    }
if len(sys.argv) < 3:
    ps = {}
    for c in casos(): ps[c] = subprocess.Popen([sys.executable, __file__, alvo, c], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True); time.sleep(.2)
    ruins = 0
    for c, p in ps.items(): t = p.communicate()[0]; print(('ok    ' if not p.returncode else 'ERRO  ') + c + ('' if not p.returncode else '\n' + t), flush=True); ruins += bool(p.returncode)
    print('casos:', len(ps), 'falhas:', ruins); sys.exit(bool(ruins))
caso = sys.argv[2]
tecla_, fazer, termina, q_auto, q_guardado, q_incompleto = casos()[caso]
raiz = tempfile.mkdtemp(prefix='m27-'); W = raiz + '/raiz'; shutil.copytree(aqui + '/raiz', W)
b = f'{W}/jogos/estados/{JOGO}.state'
fifo = raiz + '/botoes'; os.mkfifo(fifo); f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK)
P = os.path.abspath(aqui + '/../..')
env = dict(os.environ, ROTEIRO=raiz, M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-saves.sh', M27_RA_LOG=raiz + '/ra.log', SDL_VIDEODRIVER='offscreen', M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc',
           M27_NUCLEOS=W + '/nucleos', M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_ETC=W + '/etc', M27_SOM='/nada', M27_GUARDA=P + '/programas/m27-guarda/build/m27-guarda-pc', M27_QUEDA=P + '/sistema/usr/sbin/m27-queda')
qemu = ['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf'] if alvo == 'arm' else []
def cheio(t): return b'RASTATE\1MEM \x10\0\0\0%-16sEND \0\0\0\0' % t.encode()
def le(n):
    try: return open(b + n, 'rb').read()[16:32].decode().strip()
    except FileNotFoundError: return None
def ligar():
    p = subprocess.Popen(qemu + [f'{aqui}/../build/{alvo}/m27-launcher'], env=env, stderr=open(raiz + '/log', 'a'), start_new_session=True); time.sleep(4); return p
erros = 0
def espero(o, tem, quero):
    global erros
    if tem != quero: erros += 1; print(f'  {o}: veio {tem!r}, era {quero!r}')
def ate(c, s):
    t = time.time() + s
    while time.time() < t:
        if c(): return True
        time.sleep(.05)
    return False
open(W + '/etc/versao', 'w').write('teste\n')
open(W + '/jogos/.m27/recentes', 'w').write(f'{W}/jogos/{JOGO}.gba\n')
open(W + '/jogos/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ninicio_destaque=1\ntema=0\ncontinuar=1\n')
if not caso.endswith('-sem'): open(b + '.auto.guardado', 'wb').write(cheio('velho'))
if tecla_ == 'E':   # um espaço mais novo que o automático: X abre o espaço
    open(W + '/jogos/.m27/saves-ordem', 'w').write(f'1\t{W}/jogos/{JOGO}.gba\n'); open(b + '2', 'wb').write(cheio('espaco 2'))
open(raiz + '/fazer', 'w').write(fazer + '\n')
p = ligar(); outros = []
try:
    for v in (1, 0): os.write(f, struct.pack('<iiHHi' if alvo == 'arm' else '<qqHHi', 0, 0, 1, X if tecla_ == 'E' else tecla_, v)); time.sleep(.12)
    espero('jogo abriu', ate(lambda: os.path.exists(raiz + '/carregou'), 10), True); time.sleep(.5)
    espero('carregou', open(raiz + '/carregou').read().strip(), {A: 'nada', X: '.auto', 'E': 'espaco 2'}[tecla_])
    sessao = W + '/tmp/jogo'; filhos = [int(x) for x in subprocess.run(['pgrep', '-P', str(p.pid)], capture_output=True, text=True).stdout.split()]
    if termina == 'sai': espero('fechou', ate(lambda: not os.path.exists(sessao), 15), True)
    elif termina == 'pedidos':
        for _ in range(5): [os.kill(x, signal.SIGTERM) for x in filhos]; time.sleep(.05)
        espero('fechou', ate(lambda: not os.path.exists(sessao), 15), True)
        espero('pedidos que chegaram ao jogo', open(raiz + '/pedidos').read().count('pedido'), 1)
    else:
        espero('diário durante o jogo', os.path.exists(W + '/jogos/.m27/save-aberto'), True)
        if termina == 'chave': os.killpg(p.pid, signal.SIGKILL); p.wait()
        else:
            p.kill(); p.wait(); espero('o jogo fechou com o launcher', ate(lambda: not any(os.path.exists(f'/proc/{x}') for x in filhos), 8), True)
            espero('pedidos que chegaram ao jogo', open(raiz + '/pedidos').read().count('pedido'), 1)
        time.sleep(.3); p = ligar()
    time.sleep(1)
    espero('automático', le('.auto'), q_auto); espero('guardado', le('.auto.guardado'), q_guardado)
    espero('incompleto', True if os.path.exists(b + '.auto.incompleto') else None, q_incompleto)
    espero('sobrou .anterior', os.path.exists(b + '.auto.anterior'), False); espero('diário', os.path.exists(W + '/jogos/.m27/save-aberto'), False)
    q = glob.glob(W + '/jogos/.m27/quedas/*'); espero('registro da queda', len(q), 1 if fazer in ('cair', 'metade') else 0)
    if q: espero('título da queda', 'fechou sozinho' in open(q[0]).read(), True)
    espero('launcher vivo', p.poll(), None)
finally:
    try: os.killpg(p.pid, signal.SIGKILL)
    except ProcessLookupError: pass
    if erros: print(open(raiz + '/log').read()[-1500:])
    shutil.rmtree(raiz)
sys.exit(bool(erros))
