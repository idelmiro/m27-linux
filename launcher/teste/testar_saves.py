"""Confere as regras dos saves com um RetroArch de mentira: qual save o X abre, abrir um espaço, desligar na chave no meio.
Uso, dentro de codigo/ e depois de teste/montar.py:  python3 teste/testar_saves.py pc|arm [gba|nds]     (as duas partes não dependem uma da outra e podem correr juntas)"""
import glob, os, shutil, signal, struct, subprocess, sys, tempfile, time
alvo, parte = sys.argv[1], (sys.argv[2:] or ['tudo'])[0]
aqui = os.path.dirname(os.path.abspath(__file__))
raiz = tempfile.mkdtemp(prefix='m27-')
W = raiz + '/raiz'
shutil.copytree(aqui + '/raiz', W)
GBA, NDS = 'gba/Golden Sun (USA, Europe)', 'nds/Castlevania DS'
fifo = raiz + '/botoes'; os.mkfifo(fifo)
f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK)
env = dict(os.environ, ROTEIRO=raiz, M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-saves.sh', M27_RA_LOG=raiz + '/ra.log', SDL_VIDEODRIVER='offscreen',
           M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc', M27_NUCLEOS=W + '/nucleos', M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_SOM='/nada',
           M27_GUARDA=os.path.abspath(aqui + '/../../programas/m27-guarda/build/m27-guarda-pc'), M27_QUEDA=os.path.abspath(aqui + '/../../sistema/usr/sbin/m27-queda'))
qemu = ['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf'] if alvo == 'arm' else []
p, erros, no = None, [], 0
A, B, X, R1, DIR, START = 0x130, 0x131, 0x134, 0x137, 0x223, 0x13b
def tecla(c):
    for v in (1, 0): os.write(f, struct.pack('<iiHHi' if alvo == 'arm' else '<qqHHi', 0, 0, 1, c, v)); time.sleep(.12)
def ligar(jogo, continuar=1):
    global p
    open(W + '/jogos/.m27/recentes', 'w').write(f'{W}/jogos/{jogo}.{jogo[:3]}\n')
    open(W + '/jogos/.m27/launcher.conf', 'w').write(f'idioma=pt\ncolecao=0\ninicio_destaque=1\ntema=0\ncontinuar={continuar}\n')
    p = subprocess.Popen(qemu + [f'{aqui}/../build/{alvo}/m27-launcher'], env=env, stderr=open(raiz + '/log', 'w'), start_new_session=True)
    time.sleep(3)
def cortar():  # desligar na chave: tudo morre de uma vez
    os.killpg(p.pid, signal.SIGKILL); p.wait(); subprocess.run(['pkill', '-9', '-g', str(p.pid)]); time.sleep(.3)
def jogar(fazer, *teclas):
    open(raiz + '/fazer', 'w').write(fazer + '\n')
    try: os.unlink(raiz + '/carregou')
    except FileNotFoundError: pass
    for t in teclas: tecla(t); time.sleep(.3)
    for _ in range(50):
        if os.path.exists(raiz + '/carregou'): break
        time.sleep(.1)
    time.sleep(2.8)
    try: return open(raiz + '/carregou').read().strip()
    except FileNotFoundError: return '(jogo nao abriu)'
def estado(j, n): 
    try: return open(f'{W}/jogos/estados/{j}.state{n}', 'rb').read()[16:32].decode().strip()
    except FileNotFoundError: return None
def espero(o_que, tem, quero):
    print('ok   ' if tem == quero else 'ERRO ', o_que, '' if tem == quero else f'(veio {tem!r}, era {quero!r})', flush=True)
    if tem != quero: erros.append(o_que)
SALVOS = (R1, R1, R1, R1, A, DIR, A)  # da aba Início até a aba Salvos, primeiro jogo; o automático vem antes do espaço mais novo
diario = lambda: os.path.exists(W + '/jogos/.m27/save-aberto')
try:
    if parte != 'nds':
        ligar(GBA)
        espero('X abre o automático', jogar('nada', X), '.auto')
        espero('A começa do zero', jogar('salvar', A), 'nada')
        espero('salvar cria o espaço 2', (estado(GBA, 1), estado(GBA, 2)), ('1', 'espaco 2'))
        espero('depois de sair, X abre o automático', jogar('esperar salvar', X), 'saida salvar')
        cortar()
        ligar(GBA)
        espero('salvou e desligou na chave: X abre o espaço novo', jogar('nada', X), 'espaco 3')
        espero('saiu do espaço: o automático é o de agora', estado(GBA, '.auto'), 'saida nada')
        espero('sem pendência', diario(), False)
        espero('e X volta ao automático', jogar('nada', X), 'saida nada')
        open(f'{W}/jogos/estados/{GBA}.state.auto', 'wb').write(b'RASTATE\1MEM \x10\0\0\0%-16sEND \0\0\0\0' % b'antes')
        cortar(); ligar(GBA)
        espero('Salvos abre o espaço mais novo', jogar('esperar', *SALVOS), 'espaco 3')
        espero('há pendência durante o jogo', diario(), True)
        cortar(); ligar(GBA)
        espero('desligou com um espaço aberto: o automático antigo volta', estado(GBA, '.auto'), 'antes')
        espero('sem pendência', diario(), False)
        cortar(); ligar(GBA, 0)
        espero('sem "Salvar ao sair", Salvos abre o espaço', jogar('nada', *SALVOS), 'espaco 3')
        espero('e o automático antigo fica', estado(GBA, '.auto'), 'antes')
        cortar()
        # apagar o mais novo e salvar de novo repete o número: tem de contar como novo
        ligar(GBA)
        for t in SALVOS[:-1] + (X, X): tecla(t); time.sleep(.3)
        time.sleep(.5); espero('apagou o espaço 3', estado(GBA, 3), None)
        cortar(); ligar(GBA)
        espero('X abre o automático', jogar('esperar salvar', X), 'antes')
        cortar(); ligar(GBA)
        espero('o espaço 3 refeito é o mais novo', jogar('nada', X), 'espaco 3')
        cortar()
        ligar(GBA)
        for t in SALVOS[:-2] + (X, X): tecla(t); time.sleep(.3)
        time.sleep(.5); espero('o X não apaga o automático', estado(GBA, '.auto') is not None, True)
        v = estado(GBA, '.auto'); espero('Salvos carrega o automático', jogar('nada', A), v)
        cortar()
    if parte != 'gba':
        # sistema que não grava ao sair: o aviso pede mais um A
        ligar(NDS)
        espero('NDS: o aviso segura o jogo', jogar('nada', X), '(jogo nao abriu)')
        espero('NDS: B volta sem abrir', jogar('nada', B), '(jogo nao abriu)')
        espero('NDS: X abre o espaço', jogar('nada', X, A), '1')
        espero('NDS: não sobra automático', estado(NDS, '.auto'), None)
        espero('NDS: sem pendência', diario(), False)
        espero('NDS: salvar de novo', jogar('salvar', X, A), '1')
        espero('NDS: X abre o mais novo', jogar('nada', X, A), 'espaco 2')
        cortar()
finally:
    if p and p.poll() is None: cortar()
    shutil.rmtree(raiz)
print('falhas:', len(erros)); sys.exit(bool(erros))
