"""O último save bom sobrevive a falhas do cartão? Injeta falhas (falha.c) no preparo, no fechamento e na restauração.
Cada caso: joga com a falha, reabre o launcher DUAS vezes ainda com ela (tentando abrir outro jogo no meio), tira a falha, reabre e recarrega.
Depois de cada passo o save bom tem de existir, por SHA-256, e o guardado do X e do espaço não pode mudar.
Uso, depois de montar.py e do m27-guarda-pc:  python3 teste/testar_falhas.py [caso...]        (só ARM, por qemu)"""
import concurrent.futures, hashlib, os, shutil, signal, struct, subprocess, sys, tempfile, time, zlib
aqui = os.path.dirname(os.path.abspath(__file__)); P = os.path.abspath(aqui + '/../..'); JOGO = 'gba/Golden Sun (USA, Europe)'; TECLA = {'A': 0x130, 'X': 0x134, 'E': 0x134}
def cheio(t): return b'RASTATE\1MEM \x10\0\0\0%-16sEND \0\0\0\0' % t.encode()
def rzip(t, estraga=False):   # três blocos; estragar troca bytes no meio do segundo sem mudar tamanho nenhum
    dados = (cheio(t) + bytes((i * 7919 >> 3) & 255 for i in range(300000))); B = 131072; o = b'#RZIPv\1#' + struct.pack('<IQ', B, len(dados)); ini = []
    for i in range(0, len(dados), B): z = zlib.compress(dados[i:i + B]); ini.append((len(o) + 4, len(z))); o += struct.pack('<I', len(z)) + z
    if estraga: p, n = ini[1]; k = p + n // 2; o = o[:k] + bytes(b ^ 0x55 for b in o[k:k + 8]) + o[k + 8:]
    return o
h = lambda b: hashlib.sha256(b).hexdigest()
ANTIGO = cheio("antigo"); BOM, VELHO, NOVO = cheio('.auto'), cheio('velho'), cheio('saida esperar')
S, D = '.state.auto', 'jogos/estados/gba'
# nome: (tecla, fase da falha, falhas, abre?, fica pendente com a falha?, automático no fim, guardado no fim)
#  fase: preparo (desde o começo), fechar (com o jogo já aberto), metade (idem, e o jogo morre no meio da gravação)
casos = {
    'A-preparo-rename':      ('A', 'preparo', [f'rename {S}>{S}.anterior'], False, False, BOM, VELHO),
    'A-preparo-pasta':       ('A', 'preparo', [f'fsync {D}'], False, True, BOM, VELHO),
    'A-preparo-diario':      ('A', 'preparo', ['fsync save-aberto.novo'], False, False, BOM, VELHO),
    'A-preparo-diario-pasta':('A', 'preparo', ['fsync jogos/.m27'], False, False, BOM, VELHO),
    'A-preparo-volta':       ('A', 'preparo', ['syncfs /jogos', f'rename {S}.anterior>{S}'], False, True, BOM, VELHO),
    'A-preparo-syncfs':      ('A', 'preparo', ['syncfs /jogos'], False, False, BOM, VELHO),
    'X-preparo-copia':       ('X', 'preparo', [f'fsync {S}.anterior.novo'], False, False, BOM, VELHO),
    'X-preparo-rename':      ('X', 'preparo', [f'rename {S}.anterior.novo>{S}.anterior'], False, False, BOM, VELHO),
    'X-preparo-pasta':       ('X', 'preparo', [f'fsync {D}'], False, False, BOM, VELHO),
    'X-preparo-diario':      ('X', 'preparo', ['fsync save-aberto.novo'], False, False, BOM, VELHO),
    'E-preparo-rename':      ('E', 'preparo', [f'rename {S}>{S}.anterior'], False, False, BOM, VELHO),
    'E-preparo-copia':       ('E', 'preparo', [f'fsync {S}.novo'], False, False, BOM, VELHO),
    'E-preparo-pasta':       ('E', 'preparo', [f'fsync {D}'], False, True, BOM, VELHO),
    'E-preparo-volta':       ('E', 'preparo', [f'fsync {S}.novo', f'rename {S}.anterior>{S}'], False, True, BOM, VELHO),
}
for t in 'AXE':
    g = BOM if t == 'A' else VELHO
    casos.update({
        f'{t}-fechar-arquivo':  (t, 'fechar', [f'fsync {S}'], True, True, NOVO, g),
        f'{t}-fechar-perde':    (t, 'fechar', [f'perde {S}'], True, True, BOM, VELHO),
        f'{t}-fechar-pasta':    (t, 'fechar', [f'fsync {D}'], True, True, NOVO, g),
        f'{t}-fechar-diario':   (t, 'fechar', ['unlink save-aberto'], True, True, NOVO, g),
        f'{t}-fechar-descarte': (t, 'fechar', [f'rename {S}.anterior>{S}.guardado' if t == 'A' else f'unlink {S}.anterior'], True, True, NOVO, g),
        f'{t}-metade-volta':    (t, 'metade', [f'rename {S}.anterior>{S}'], True, True, BOM, VELHO),
        f'{t}-foto':            (t, 'preparo', [f'rename {S}.png>{S}.anterior.png', f'rename {S}.anterior.png>{S}.guardado.png', f'fsync {S}.png', f'fsync {S}.anterior.png.novo'], True, False, NOVO, g),
        f'{t}-bloco-estragado': (t, 'estragado', [], True, False, BOM, VELHO),
        f'{t}-bloco-certo':     (t, 'certo', [], True, False, rzip('novo'), g),
    })
casos.update({'A-sobra-sem-diario': ('A', 'sobra', [], True, False, NOVO, BOM), 'A-antes-estragado': ('A', 'ruim', [], True, False, NOVO, VELHO)})
# Erro de leitura ou de gravação não é corrupção: enquanto a falha durar, TODOS os arquivos do save ficam idênticos, e não só um bom.
#  dois: sem diário, com o automático recente e um .anterior mais antigo, os dois válidos. ruim2: idem, com o automático comprovadamente estragado.
BOMZ, RUIMZ = rzip('bom'), rzip('bom', True); antigos = set(casos)
for t in 'AXE':
    g = BOM if t == 'A' else VELHO
    casos.update({
        f'{t}-dois-arquivo':      (t, 'dois', [f'fsync {S}'], False, False, BOM, VELHO),
        f'{t}-dois-pasta':        (t, 'dois', [f'fsync {D}'], False, False, BOM, VELHO),
        f'{t}-dois-leitura':      (t, 'dois', [f'le {S}'], False, False, BOM, VELHO),
        f'{t}-dois-leitura-meio': (t, 'dois', [f'lemeio {S}'], False, False, BOMZ, VELHO),
        f'{t}-dois-stat':         (t, 'dois', [f'stat {S}.anterior'], False, False, BOM, VELHO),
        f'{t}-ruim2-leitura':     (t, 'ruim2', [f'le {S}.anterior'], False, False, ANTIGO, VELHO),
        f'{t}-fechar-leitura':    (t, 'fechar', [f'le {S}'], True, True, NOVO, g),
        f'{t}-fechar-stat':       (t, 'fechar', [f'stat {S}.guardado>{S}'], True, True, NOVO, g),
        f'{t}-metade-leitura-anterior': (t, 'metade', [f'le {S}.anterior'], True, True, BOM, VELHO),
    })
casos.update({
    'A-fechar-leitura-anterior':      ('A', 'fechar', [f'le {S}.anterior'], True, True, NOVO, BOM),
    'A-fechar-leitura-anterior-meio': ('A', 'fechar', [f'lemeio {S}.anterior'], True, True, NOVO, BOMZ),
    'X-copia-estragada':              ('X', 'copia', [], True, False, BOM, VELHO),   # o jogo cai sem gravar e a cópia do X estragou: o original fica
})
def um(caso):
    tecla, fase, falhas, abre, pendente, q_auto, q_guardado = casos[caso]; fixo = caso not in antigos; BOM = BOMZ if BOMZ in (q_auto, q_guardado) else cheio('.auto'); foto = []; erros = []; linhas = []
    raiz = tempfile.mkdtemp(prefix='m27f-'); W = raiz + '/raiz'; shutil.copytree(aqui + '/raiz', W); b = f'{W}/jogos/{JOGO}'.replace('/jogos/', '/jogos/estados/') + '.state'; dia = W + '/jogos/.m27/save-aberto'
    fifo = raiz + '/botoes'; os.mkfifo(fifo); f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK); ctl = raiz + '/falhas'
    env = dict(os.environ, ROTEIRO=raiz, M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-saves.sh', M27_RA_LOG=raiz + '/ra.log', SDL_VIDEODRIVER='offscreen', M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc', M27_NUCLEOS=W + '/nucleos',
               M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_ETC=W + '/etc', M27_SOM='/nada', FALHAS=ctl, M27_GUARDA=P + '/programas/m27-guarda/build/m27-guarda-pc', M27_QUEDA=P + '/sistema/usr/sbin/m27-queda')
    def le(n):
        try: return open(b + n, 'rb').read()
        except FileNotFoundError: return None
    def espero(o, tem, quero):
        if tem != quero: erros.append(f'  {o}: veio {tem!r}, era {quero!r}')
    def confere(passo):
        tem = {n: h(d)[:8] for n in ('.auto', '.auto.anterior', '.auto.guardado', '.auto.incompleto') if (d := le(n)) is not None}
        linhas.append(f"  {passo}: " + ' '.join(f'{k[5:] or "auto"}={v}' for k, v in tem.items()) + (' DIARIO' if os.path.exists(dia) else ''))
        if fixo and falhas and passo != 'sem a falha':
            agora = {n: le(n) for n in ('.auto', '.auto.anterior', '.auto.guardado', '.auto.incompleto')}; agora['diario'] = open(dia, 'rb').read() if os.path.exists(dia) else None
            if not foto: foto.append(agora)
            espero(passo + ': mudou', [k for k in agora if agora[k] != foto[0][k]], [])
        espero(passo + ': save bom existe', any(le(n) == BOM for n in ('.auto', '.auto.anterior', '.auto.guardado')) or le('.auto') == q_auto, True)
        if tecla != 'A': espero(passo + ': guardado não mudou', le('.auto.guardado'), VELHO)
    def ligar(jogo=JOGO + '.gba'):
        open(W + '/jogos/.m27/recentes', 'w').write(f'{W}/jogos/{jogo}\n')
        p = subprocess.Popen(['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf', '-E', 'LD_PRELOAD=' + aqui + '/../build/falha.so', os.environ.get('LANCADOR', aqui + '/../build/arm/m27-launcher')], env=env, stderr=open(raiz + '/log', 'a'), start_new_session=True); time.sleep(4); return p
    def mata(p): os.killpg(p.pid, signal.SIGKILL); p.wait(); time.sleep(.2)
    def aperta(c):
        for v in (1, 0): os.write(f, struct.pack('<iiHHi', 0, 0, 1, c, v)); time.sleep(.12)
    def abriu(s):
        t = time.time() + s
        while time.time() < t:
            if os.path.exists(raiz + '/carregou'): return True
            time.sleep(.05)
        return False
    open(W + '/etc/versao', 'w').write('teste\n'); open(W + '/jogos/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ninicio_destaque=1\ntema=0\ncontinuar=1\n')
    open(b + '.auto.guardado', 'wb').write(VELHO)
    if tecla == 'E': open(W + '/jogos/.m27/saves-ordem', 'w').write(f'1\t{W}/jogos/{JOGO}.gba\n'); open(b + '2', 'wb').write(cheio('espaco 2'))
    if BOM == BOMZ: open(b + '.auto', 'wb').write(BOM)
    if fase in ('dois', 'ruim2'):
        open(b + '.auto.anterior', 'wb').write(ANTIGO)
        if fase == 'ruim2': open(b + '.auto', 'wb').write(RUIMZ)
        BOM = ANTIGO if fase == 'ruim2' else BOM; confere('antes')
    if fase == 'sobra': os.rename(b + '.auto', b + '.auto.anterior')
    if fase == 'ruim': open(b + '.auto', 'wb').write(BOM[:20])
    if fase in ('estragado', 'certo'): open(raiz + '/saida.bin', 'wb').write(rzip('novo', fase == 'estragado'))
    open(raiz + '/fazer', 'w').write({'metade': 'metade', 'estragado': 'arquivo', 'certo': 'arquivo', 'copia': 'cair'}.get(fase, 'esperar') + '\n')
    por = lambda: open(ctl, 'w').write('\n'.join(falhas) + '\n')
    p = None
    try:
        if fase in ('preparo', 'dois', 'ruim2'): por()
        p = ligar(); aperta(TECLA[tecla]); espero('abriu', abriu(8 if abre else 3), abre)
        if abre:
            if fase != 'preparo': por()
            filhos = [int(x) for x in subprocess.run(['pgrep', '-P', str(p.pid)], capture_output=True, text=True).stdout.split()]; time.sleep(.5)
            if fase == 'copia': open(b + '.auto.anterior', 'wb').write(BOM[:20])
            if fase not in ('copia', 'metade', 'estragado', 'certo'): [os.kill(x, signal.SIGTERM) for x in filhos]
            t = time.time() + 15
            while os.path.exists(W + '/tmp/jogo') and time.time() < t: time.sleep(.05)
        time.sleep(1); espero('launcher vivo', p.poll(), None)
        if fase != 'ruim': confere('com a falha')
        espero('diário com a falha', os.path.exists(dia), pendente)
        for vez in (1, 2):   # a falha continua: reabrir, e tentar abrir OUTRO jogo, não pode custar o save
            if fase in ('sobra', 'ruim', 'copia'): break
            if fase in ('dois', 'ruim2'):   # sem diário, quem tem de ser barrado é o próprio jogo, pelos mesmos botões
                mata(p); p = ligar(); confere(f'reabriu {vez}'); aperta(TECLA[tecla]); espero(f'o jogo ficou barrado {vez}', abriu(3), False); confere(f'tentou abrir {vez}'); continue
            mata(p); p = ligar('snes/Chrono Trigger (USA).sfc'); confere(f'reabriu {vez}'); espero(f'diário ao reabrir {vez}', os.path.exists(dia), pendente)
            if pendente:
                if os.path.exists(raiz + '/carregou'): os.unlink(raiz + '/carregou')
                aperta(TECLA['A']); espero('outro jogo ficou barrado', abriu(2), False); confere(f'tentou outro {vez}')
        if falhas: espero('a falha aconteceu', os.path.exists(ctl + '.log'), True)
        mata(p); open(ctl, 'w').close(); open(W + '/jogos/.m27/saves-ordem', 'w').write(f'9\t{W}/jogos/{JOGO}.gba\n'); p = ligar()
        if fase in ('dois', 'ruim2'):   # a sobra só é resolvida ao abrir o jogo: X, conferindo o que carregou, e sair sem gravar
            open(raiz + '/fazer', 'w').write('cair\n'); aperta(TECLA['X']); espero('abriu sem a falha', abriu(8), True)
            espero('X abriu com', h(le('.auto') or b''), h(q_auto)); t = time.time() + 12
            while os.path.exists(W + '/tmp/jogo') and time.time() < t: time.sleep(.05)
            time.sleep(1); os.unlink(raiz + '/carregou'); mata(p); p = ligar()
        if fase != 'ruim': confere('sem a falha')
        espero('automático no fim', h(le('.auto') or b''), h(q_auto)); espero('guardado no fim', h(le('.auto.guardado') or b''), h(q_guardado)); espero('sobrou .anterior', le('.auto.anterior'), None); espero('sobrou diário', os.path.exists(dia), False)
        if fase == 'ruim2': espero('o estragado foi separado', le('.auto.incompleto') == RUIMZ, True)
        if fase == 'dois': espero('sobrou .incompleto', le('.auto.incompleto'), None)
        if fase == 'estragado': espero('o estragado foi separado', le('.auto.incompleto') == rzip('novo', True), True)
        if os.path.exists(raiz + '/carregou'): os.unlink(raiz + '/carregou')
        open(raiz + '/fazer', 'w').write('esperar\n'); aperta(TECLA['X']); espero('recarregou', abriu(8), True)
        espero('recarregou o arquivo', h(le('.auto') or b''), h(q_auto))
        if q_auto[:6] != b'#RZIPv': espero('o que recarregou', open(raiz + '/carregou').read().strip(), q_auto[16:32].decode().strip())
    except Exception as e: erros.append('  ' + repr(e))
    finally:
        if p and p.poll() is None: mata(p)
        subprocess.run(['pkill', '-9', '-f', raiz])
        if erros: linhas.append(open(raiz + '/log').read()[-1200:])
        shutil.rmtree(raiz, ignore_errors=True); os.close(f)
    return caso, erros, linhas
os.makedirs(aqui + '/../build', exist_ok=True); subprocess.run(['arm-linux-gnueabihf-gcc', '-shared', '-fPIC', '-O1', '-o', aqui + '/../build/falha.so', aqui + '/falha.c', '-ldl'], check=True)
ruins = 0; quais = sys.argv[1:] or list(casos)
with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JUNTOS', 2 * os.cpu_count()))) as ex:
    for c, e, l in ex.map(um, quais): print(('ERRO  ' if e else 'ok    ') + c, *e, *l, sep='\n', flush=True); ruins += bool(e)
print('casos:', len(quais), 'falhas:', ruins); sys.exit(bool(ruins))
