"""Dois pontos da 2.2-e1d: sair do N64 antes de a retomada valer, e saves-ordem que o cartão não entrega.
O emulador de mentira grava um save inteiro, mas de outro ponto ("saida ..."), que é o que o N64 fez no console. Cada caso reabre o
launcher duas vezes depois do fechamento (com a falha, se houver), tira a falha, reabre e confere o que o X carrega.
Uso, depois de montar.py e do m27-guarda-pc:  python3 teste/testar_retomada.py [caso...]        (só ARM, por qemu)"""
import concurrent.futures, hashlib, os, shutil, signal, struct, subprocess, sys, tempfile, time
aqui = os.path.dirname(os.path.abspath(__file__)); P = os.path.abspath(aqui + '/../..'); A, X, SEL, STA = 0x130, 0x134, 0x13a, 0x13b
def cheio(t): return b'RASTATE\1MEM \x10\0\0\0%-16.16sEND \0\0\0\0' % t.encode()
h = lambda b: hashlib.sha256(b).hexdigest()[:8] if b is not None else None
BOM, VELHO, ESP = cheio('bom'), cheio('velho'), cheio('espaco 2'); S = '.state.auto'; D = 'jogos/estados/n64'
# nome: (abre por, o que o jogo faz, como termina, segundos até terminar, falhas no fechamento, no fim o automático é, há breve?)
#  abre por: X (automático), E (X num espaço mais novo), e (idem, sem automático)
#  termina: pedido (SIGTERM no guarda), combo (SELECT + START, e o jogo sai sozinho), nada (sai sozinho), chave, launcher (só ele morre)
ant, nov = 'bom', 'saida'
c1 = {
    'cedo-pedido':         ('X', 'esperar', 'pedido', 5, [], ant, 1),
    'cedo-combo':          ('X', 'combo', 'combo', 5, [], ant, 1),
    'cedo-sozinho':        ('X', 'sozinho 5', 'nada', 0, [], ant, 1),
    'cedo-sem-gravar':     ('X', 'some', 'pedido', 5, [], ant, 0),
    'cedo-cai':            ('X', 'cair', 'nada', 0, [], ant, 0),
    'cedo-metade':         ('X', 'metade', 'nada', 0, [], ant, 0),
    'cedo-grava-devagar':  ('X', 'devagar 12', 'pedido', 12, [], ant, 1),      # pedido aos 12 s, sai aos 24: o tempo de gravação não conta
    'combo-grava-devagar': ('X', 'combo 11', 'combo', 12, [], ant, 1),
    'cedo-chave':          ('X', 'esperar', 'chave', 5, [], ant, 0),
    'cedo-gravou-chave':   ('X', 'grava-fica 3', 'chave', 6, [], ant, 1),      # o save novo ficou inteiro, e a energia caiu antes da decisão
    'cedo-launcher':       ('X', 'esperar', 'launcher', 5, [], ant, 1),
    'incerto-sozinho':     ('X', 'sozinho 18', 'nada', 0, [], ant, 1),         # saiu aos 18 s sem pedido visto: pode ter pedido antes dos 15
    'incerto-gravando':    ('X', 'grava-fica 14', 'chave', 24, [], ant, 1),    # aos 21 s ele já estava gravando: não se confirma
    'tarde-pedido':        ('X', 'esperar', 'pedido', 17, [], nov, 0),
    'tarde-combo':         ('X', 'combo', 'combo', 17, [], nov, 0),
    'tarde-sozinho':       ('X', 'sozinho 25', 'nada', 0, [], nov, 0),
    'tarde-gravou-chave':  ('X', 'grava-fica 25', 'chave', 28, [], nov, 0),
    'tarde-launcher':      ('X', 'esperar', 'launcher', 25, [], nov, 0),
    'tarde-confirma-falha':('X', 'esperar', 'pedido', 25, ['rename save-aberto.novo>save-aberto'], ant, 1),   # sem gravar "certa", fica a dúvida
    'copia-estragada':     ('X', 'esperar', 'pedido', 5, 'estraga', nov, 0),   # o de antes não existe mais: o novo é o que resta
    'espaco-cedo':         ('E', 'esperar', 'pedido', 5, [], ant, 1),
    'espaco-tarde':        ('E', 'esperar', 'pedido', 17, [], nov, 0),
    'espaco-cedo-sem-auto':('e', 'esperar', 'pedido', 5, [], None, 1),
}
for t in 'XEe':
    f = None if t == 'e' else ant
    c1.update({
        f'{t}-corte-decisao':  (t, 'esperar', 'pedido', 5, ['rename save-aberto.novo>save-aberto'], f, 1),
        f'{t}-corte-lado':     (t, 'esperar', 'pedido', 5, [f'rename {S}>{S}.breve'], f, 1),
        f'{t}-corte-pasta':    (t, 'esperar', 'pedido', 5, [f'fsync {D}'], f, 1),
        f'{t}-corte-diario':   (t, 'esperar', 'pedido', 5, ['unlink save-aberto'], f, 1),
    })
    if t != 'e': c1[f'{t}-corte-volta'] = (t, 'esperar', 'pedido', 5, [f'rename {S}.anterior>{S}'], f, 1)
# saves-ordem: dois jogos, o espaço 2 mais novo que o automático, e mais 60 linhas para a leitura precisar de duas partes
c2 = {'ordem-' + n: f for n, f in {'le': ['le saves-ordem'], 'meio': ['lemeio saves-ordem'], 'fechar-rename': ['rename saves-ordem.novo>saves-ordem'], 'fechar-fsync': ['fsync saves-ordem.novo'], 'ausente': None}.items()}
class Mesa:
    def __init__(m, jogo):
        m.raiz = tempfile.mkdtemp(prefix='m27r-'); W = m.W = m.raiz + '/raiz'; shutil.copytree(aqui + '/raiz', W); m.jogo = jogo; m.p = None; m.erros = []; m.linhas = []
        d, n = jogo.split('/'); os.makedirs(f'{W}/jogos/estados/{d}', exist_ok=True); m.b = f'{W}/jogos/estados/{d}/{n.rsplit(".", 1)[0]}.state'; m.dia = W + '/jogos/.m27/save-aberto'; m.ordem = W + '/jogos/.m27/saves-ordem'
        fifo = m.raiz + '/botoes'; os.mkfifo(fifo); m.f = os.open(fifo, os.O_RDWR | os.O_NONBLOCK); m.ctl = m.raiz + '/falhas'; open(m.ctl, 'w').close()
        m.env = dict(os.environ, ROTEIRO=m.raiz, M27_BOTOES=fifo, M27_RETROARCH=aqui + '/retroarch-de-saves.sh', M27_RA_LOG=m.raiz + '/ra.log', SDL_VIDEODRIVER='offscreen', M27_JOGOS=W + '/jogos', M27_CONF=W + '/etc', M27_NUCLEOS=W + '/nucleos',
                     M27_SYS=W + '/sys', M27_TMP=W + '/tmp', M27_ETC=W + '/etc', M27_SOM='/nada', FALHAS=m.ctl, M27_GUARDA=P + '/programas/m27-guarda/build/m27-guarda-pc', M27_QUEDA=P + '/sistema/usr/sbin/m27-queda')
        open(W + '/etc/versao', 'w').write('teste\n'); open(W + '/jogos/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ninicio_destaque=1\ntema=0\ncontinuar=1\n')
    def le(m, n):
        try: return open(m.b + n, 'rb').read()
        except FileNotFoundError: return None
    def espero(m, o, tem, quero):
        if tem != quero: m.erros.append(f'  {o}: veio {tem!r}, era {quero!r}')
    def nota(m, passo):
        m.linhas.append(f'  {passo}: ' + ' '.join(f'{n[1:]}={h(m.le(n))}' for n in ('.auto', '.auto.anterior', '.auto.guardado', '.auto.breve', '.auto.incompleto', '2') if m.le(n) is not None) + (' DIARIO ' + (open(m.dia).read().split('\n') + [''] * 5)[4] if os.path.exists(m.dia) else ''))
    def ligar(m, jogo=None):
        open(m.W + '/jogos/.m27/recentes', 'w').write(f'{m.W}/jogos/{jogo or m.jogo}\n')
        m.p = subprocess.Popen(['qemu-arm-static', '-L', '/usr/arm-linux-gnueabihf', '-E', 'LD_PRELOAD=' + aqui + '/../build/falha.so', os.environ.get('LANCADOR', aqui + '/../build/arm/m27-launcher')], env=m.env, stderr=open(m.raiz + '/log', 'a'), start_new_session=True); time.sleep(4)
    def mata(m):
        if m.p and m.p.poll() is None: os.killpg(m.p.pid, signal.SIGKILL); m.p.wait(); time.sleep(.2)
    def botao(m, c, v): os.write(m.f, struct.pack('<iiHHi', 0, 0, 1, c, v)); time.sleep(.12)
    def aperta(m, c): m.botao(c, 1); m.botao(c, 0)
    def abriu(m, s):
        t = time.time() + s
        while time.time() < t:
            if os.path.exists(m.raiz + '/carregou'): m.t0 = time.time(); return True
            time.sleep(.05)
        return False
    def carregou(m): time.sleep(.1); return open(m.raiz + '/carregou').read().strip()
    def fazer(m, x):
        open(m.raiz + '/fazer', 'w').write(x + '\n')
        if os.path.exists(m.raiz + '/carregou'): os.unlink(m.raiz + '/carregou')
    def filhos(m): return [int(x) for x in subprocess.run(['pgrep', '-P', str(m.p.pid)], capture_output=True, text=True).stdout.split()]
    def esperar_fim(m, s=25):
        t = time.time() + s
        while os.path.exists(m.W + '/tmp/jogo') and time.time() < t: time.sleep(.05)
        time.sleep(1); m.espero('o jogo fechou', os.path.exists(m.W + '/tmp/jogo'), False)
    def fim(m):
        m.mata(); subprocess.run(['pkill', '-9', '-f', m.raiz])
        if m.erros: m.linhas.append(open(m.raiz + '/log').read()[-1500:])
        shutil.rmtree(m.raiz, ignore_errors=True); os.close(m.f)
def retomada(caso):
    t, faz, termina, quando, falhas, q_auto, q_breve = c1[caso]; m = Mesa('n64/Paper Mario.n64'); novo = cheio('saida ' + faz); estraga = falhas == 'estraga'
    final = BOM if q_auto == ant else novo if q_auto else None
    try:
        if t != 'e': open(m.b + '.auto', 'wb').write(BOM)
        open(m.b + '.auto.guardado', 'wb').write(VELHO); open(m.ordem, 'w').write(f'{1 if t != "X" else 9}\t{m.W}/jogos/{m.jogo}\n')
        if t != 'X': open(m.b + '2', 'wb').write(ESP)
        antes_ordem = open(m.ordem).read(); m.nota('antes'); m.ligar(); m.fazer(faz); m.aperta(X); m.espero('abriu', m.abriu(8), True); m.espero('carregou', m.carregou(), 'bom' if t == 'X' else 'espaco 2')
        if estraga: open(m.b + '.auto.anterior', 'wb').write(BOM[:20])
        elif falhas: open(m.ctl, 'w').write('\n'.join(falhas) + '\n')
        fs = m.filhos(); time.sleep(max(0, m.t0 + quando - time.time()))
        if termina == 'pedido': [os.kill(x, signal.SIGTERM) for x in fs]
        elif termina == 'combo': m.botao(SEL, 1); m.botao(STA, 1); open(m.raiz + '/combo', 'w').close(); time.sleep(.3); m.botao(STA, 0); m.botao(SEL, 0)
        if termina == 'chave': m.mata()
        elif termina == 'launcher':
            m.p.kill(); m.p.wait(); f = time.time() + 20
            while any(os.path.exists(f'/proc/{x}') for x in fs) and time.time() < f: time.sleep(.05)
            subprocess.run(['rm', '-f', m.W + '/tmp/jogo'])
        else: m.esperar_fim(35)
        m.nota('fechou')
        for v in (1, 2):   # com a falha, se houver: nada se perde e a decisão não muda
            m.mata(); m.ligar('snes/Chrono Trigger (USA).sfc'); m.nota(f'reabriu {v}')
            tem = [m.le(n) for n in ('.auto', '.auto.anterior', '.auto.breve')]
            if final == BOM: m.espero(f'reabriu {v}: o de antes existe', BOM in tem, True)
            if q_breve: m.espero(f'reabriu {v}: o novo existe', novo in tem, True)
            m.espero(f'reabriu {v}: guardado', h(m.le('.auto.guardado')), h(VELHO))
            if falhas and not estraga and caso != 'tarde-confirma-falha': m.espero(f'reabriu {v}: pendente', os.path.exists(m.dia), True)
        if falhas and not estraga: m.espero('a falha aconteceu', os.path.exists(m.ctl + '.log'), True)
        m.mata(); open(m.ctl, 'w').close(); m.ligar(); m.nota('sem a falha')
        m.espero('automático', h(m.le('.auto')), h(final)); m.espero('breve', h(m.le('.auto.breve')), h(novo) if q_breve else None); m.espero('guardado', h(m.le('.auto.guardado')), h(VELHO))
        m.espero('sobrou .anterior', m.le('.auto.anterior'), None); m.espero('sobrou diário', os.path.exists(m.dia), False)
        if q_breve: m.espero('saves-ordem', open(m.ordem).read(), antes_ordem)
        m.fazer('some'); m.aperta(X); m.espero('recarregou', m.abriu(8), True)
        m.espero('recarregou o ponto', m.carregou(), 'espaco 2' if t != 'X' and q_auto != nov else final[16:32].decode().strip())
    except Exception as e: m.erros.append('  ' + repr(e))
    finally: m.fim()
    return caso, m.erros, m.linhas
def ordem(caso):
    falhas = c2[caso]; m = Mesa('n64/Paper Mario.n64'); outro = 'gba/Golden Sun (USA, Europe).gba'; fechar = 'fechar' in caso
    try:
        for b in (m.b, f'{m.W}/jogos/estados/gba/Golden Sun (USA, Europe).state'): open(b + '.auto', 'wb').write(BOM); open(b + '2', 'wb').write(ESP)
        texto = ''.join(f'{i}\t{m.W}/jogos/snes/{"enchimento " * 2}{i:03}.sfc\n' for i in range(60)) + f'1\t{m.W}/jogos/{m.jogo}\n1\t{m.W}/jogos/{outro}\n'
        k = 0
        while len(texto) < 4400: texto = f'7\t/x/{k:04}{"y" * 60}\n' + texto; k += 1
        texto = texto if len(texto) < 8000 else ''.join(x + '\n' for x in texto.split('\n')[-1 - 7000 * 63 // len(texto):-1])
        if falhas is None: texto = ''; os.path.exists(m.ordem) and os.unlink(m.ordem)
        else: open(m.ordem, 'w').write(texto); m.espero('tamanho do índice serve ao teste', 4096 < len(texto) < 8192, True)
        soma = lambda: h(open(m.ordem, 'rb').read()) if os.path.exists(m.ordem) else None
        ini = soma(); estados = lambda: [h(m.le(n)) for n in ('.auto', '2', '.auto.anterior')]; e0 = estados(); m.linhas.append(f'  índice {len(texto)} bytes {ini}')
        if falhas is None: m.ligar(); m.fazer('some'); m.aperta(X); m.espero('ausente: X abre o automático', m.abriu(8) and m.carregou(), 'bom'); return caso, m.erros, m.linhas
        if not fechar:
            open(m.ctl, 'w').write('\n'.join(falhas) + '\n')
            for v, j in ((1, m.jogo), (2, outro)):
                m.mata(); m.ligar(j); m.fazer('esperar')
                for c in (X, A): m.aperta(c); m.espero(f'{j} tecla {c:x}: barrado', m.abriu(3), False)
                m.espero(f'{j}: índice igual', soma(), ini); m.espero(f'{j}: saves iguais', estados(), e0); m.espero('sem diário', os.path.exists(m.dia), False); m.linhas.append(f'  com a falha, {j}: índice {soma()}')
            m.espero('a falha aconteceu', os.path.exists(m.ctl + '.log'), True)
            open(m.ctl, 'w').close(); m.fazer('some'); m.aperta(X); m.espero('sem reabrir o launcher, X abre o espaço', m.abriu(8) and m.carregou(), 'espaco 2'); m.esperar_fim(); m.mata(); m.ligar(); m.fazer('some'); m.aperta(X)
            m.espero('o outro jogo abre o espaço', m.abriu(8) and m.carregou(), 'espaco 2'); m.esperar_fim(); m.espero('índice no fim', soma(), ini); m.linhas.append(f'  sem a falha: índice {soma()}')
        else:   # a marca nova não é gravada ao fechar: fica pendente, e o X não pode abrir o espaço mais velho depois
            m.jogo = outro; m.b = f'{m.W}/jogos/estados/gba/Golden Sun (USA, Europe).state'; m.ligar(); m.fazer('esperar'); m.aperta(X); m.espero('X abre o espaço', m.abriu(8) and m.carregou(), 'espaco 2')
            open(m.ctl, 'w').write('\n'.join(falhas) + '\n'); [os.kill(x, signal.SIGTERM) for x in m.filhos()]; m.esperar_fim(); m.nota('fechou')
            for v in (1, 2): m.espero(f'pendente {v}', os.path.exists(m.dia), True); m.espero('índice igual', soma(), ini); m.mata(); m.ligar(); m.nota(f'reabriu {v}')
            open(m.ctl, 'w').close(); m.mata(); m.ligar(); m.nota('sem a falha'); m.espero('sobrou diário', os.path.exists(m.dia), False); m.espero('linhas', len(open(m.ordem).read().split('\n')), len(texto.split('\n')))
            m.fazer('some'); m.aperta(X); m.espero('X abre o automático novo', m.abriu(8) and m.carregou(), 'saida esperar')
    except Exception as e: m.erros.append('  ' + repr(e))
    finally: m.fim()
    return caso, m.erros, m.linhas
os.makedirs(aqui + '/../build', exist_ok=True); subprocess.run(['arm-linux-gnueabihf-gcc', '-shared', '-fPIC', '-O1', '-o', aqui + '/../build/falha.so', aqui + '/falha.c', '-ldl'], check=True)
ruins = 0; quais = sys.argv[1:] or list(c1) + list(c2)
with concurrent.futures.ThreadPoolExecutor(int(os.environ.get('JUNTOS', os.cpu_count()))) as ex:
    for c, e, l in ex.map(lambda c: retomada(c) if c in c1 else ordem(c), quais): print(('ERRO  ' if e else 'ok    ') + c, *e, *l, sep='\n', flush=True); ruins += bool(e)
print('casos:', len(quais), 'falhas:', ruins); sys.exit(bool(ruins))
