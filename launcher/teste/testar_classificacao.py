"""Classificação e ocultos da Etapa 3, com o launcher do console (qemu) no modo --foto: anda pelas cinco abas, abre cada jogo e confere o
caminho que ele abriria. Cada passada é um launcher novo, ou seja, vale também como reinício.
Uso, depois de montar.py:  python3 teste/testar_classificacao.py"""
import hashlib, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
aqui = os.path.dirname(os.path.abspath(__file__)); P = os.path.abspath(aqui + '/../..')
LANC = os.environ.get('LANCADOR', aqui + '/../build/arm/m27-launcher')
CONF = open(P + '/sistema/etc/m27/sistemas.conf').read()
DOIS = ['dreamcast/Crazy-Taxi/disc.gdi', 'dreamcast/Ikaruga/disc.gdi']
N64 = ['n64/Mario Kart 64 (USA).z64', 'n64/Mario Kart 64 - Amped Up.z64', 'n64/Paper Mario.n64']
erros = []; linhas = []

def cheio(t): return b'RASTATE\1MEM \x10\0\0\0%-16sEND \0\0\0\0' % t.encode()
class Cartao:
    def __init__(c):
        c.t = tempfile.mkdtemp(prefix='m27-'); c.W = W = c.t + '/raiz'; c.J = J = W + '/jogos'
        for d in ('etc/nucleos', 'nucleos', 'tmp', 'jogos/.m27', 'jogos/colecoes', 'jogos/estados/Crazy-Taxi', 'jogos/estados/Ikaruga', 'jogos/estados/gba'): os.makedirs(f'{W}/{d}')
        shutil.copytree(aqui + '/raiz/sys', W + '/sys')
        open(W + '/etc/sistemas.conf', 'w').write(CONF); open(W + '/etc/retroarch.cfg', 'w').close()
        for n in set(l.split('|')[4] for l in CONF.splitlines() if l and l[0] not in '#=') | {'mgba'}:   # o GBA, sem BIOS própria, abre no mgba
            open(f'{W}/nucleos/{n}_libretro.so', 'w').close()
            o = f'{P}/sistema/etc/m27/nucleos/{n}.cfg'
            if os.path.exists(o): shutil.copy(o, W + '/etc/nucleos/')
        c.jogos = DOIS + N64 + ['gba/Um.gba', 'gba/Dois.gba']
        for g in c.jogos: os.makedirs(os.path.dirname(f'{J}/{g}'), exist_ok=True); open(f'{J}/{g}', 'w').write('conteudo de ' + g)
        todos = ''.join(f'{J}/{g}\n' for g in c.jogos)
        open(J + '/.m27/recentes', 'w').write(todos); open(J + '/.m27/favoritos', 'w').write(todos)
        open(J + '/colecoes/Teste.txt', 'w').write(''.join(f'{g.split("/")[0]}/{g.split("/")[-1]}\n' for g in c.jogos))
        for g in ('Crazy-Taxi/disc', 'Ikaruga/disc', 'gba/Um'): open(f'{J}/estados/{g}.state1', 'wb').write(cheio(g[-4:]))
        open(J + '/.m27/ajustes', 'w').write('10 50 0 1\n'); c.pref()
    def pref(c, **k): open(c.J + '/.m27/launcher.conf', 'w').write('idioma=pt\ncolecao=0\ntema=0\ninicio_destaque=1\ngrade_sistemas=0\ngrade_sistema=0\ncontinuar=0\n' + ''.join(f'{a}={b}\n' for a, b in k.items()))
    def classe(c, *l): open(c.J + '/.m27/classificacao', 'w').write(''.join(f'{e}\t{c.J}/{x}\n' for e, x in l))
    def lida(c):
        try: return sorted(l.replace(c.J + '/', '') for l in open(c.J + '/.m27/classificacao').read().splitlines() if l[:1] != '#')
        except FileNotFoundError: return []
    def roda(c, passos, guardar=None):
        d = guardar or c.t + '/fotos'; os.makedirs(d, exist_ok=True)
        env = dict(os.environ, M27_JOGOS=c.J, M27_CONF=c.W + '/etc', M27_NUCLEOS=c.W + '/nucleos', M27_SYS=c.W + '/sys', M27_TMP=c.W + '/tmp', M27_SOM='/nada')
        r = subprocess.run(['qemu-arm', '-L', '/usr/arm-linux-gnueabihf', LANC, '--foto', d] + passos.split(), env=env, capture_output=True, text=True, timeout=100)
        if r.returncode: erros.append('launcher saiu com %d' % r.returncode); print(r.stderr[-400:])
        if os.environ.get('VER'): print(passos, r.stdout[-3000:], r.stderr[-500:])
        return [x.replace(c.J + '/', '') for x in re.findall(r'^abriria .*\[([^\]]*(?:\[[^\]]*\])?[^\]]*)\] *$', r.stdout, re.M)]
    def abas(c):
        """o que aparece em cada aba; A A abre também os que mostram o aviso de salvar (o segundo A, nos outros, não faz nada)"""
        lista = lambda n, tecla: f' A A VOLTOU {tecla}' * n
        o = {'inicio': c.roda('espera:1' + lista(8, 'DIR')), 'favoritos': c.roda('R1 R1' + lista(8, 'BAIXO')), 'colecoes': c.roda('R1 R1 R1 A' + lista(8, 'BAIXO')), 'sistemas': [], 'salvos': []}
        for i in range(4): o['sistemas'] += c.roda('R1' + ' BAIXO' * i + ' A' + lista(4, 'BAIXO'))
        for i in range(3): o['salvos'] += c.roda('R1 R1 R1 R1' + ' BAIXO' * i + ' A A A')
        return {k: sorted(set(v)) for k, v in o.items()}
    def resumo(c): return {os.path.relpath(os.path.join(a, f), c.J): hashlib.sha256(open(os.path.join(a, f), 'rb').read()).hexdigest() for a, _, fs in os.walk(c.J) for f in fs if '.m27' not in a}
    def fim(c): shutil.rmtree(c.t)

def espero(nome, tem, quero):
    linhas.append(('ok    ' if tem == quero else 'ERRO  ') + nome + ('' if tem == quero else f'\n      veio {tem!r}\n      era  {quero!r}'))
    if tem != quero: erros.append(nome)
def sem(l, *fora): return sorted(x for x in l if not any(x.startswith(f) for f in fora))

def padrao():
    c = Cartao(); a = c.abas()
    for k in ('inicio', 'favoritos', 'colecoes', 'sistemas'): espero(f'nada começa oculto: {k}', a[k], sorted(c.jogos))
    espero('nada começa oculto: salvos', a['salvos'], sorted(DOIS + ['gba/Um.gba']))
    espero('sem escolhas, nenhum arquivo é criado', os.path.exists(c.J + '/.m27/classificacao'), False); c.fim()
def sistema_oculto():
    c = Cartao(); antes = c.resumo()
    c.roda('R1 L2 BAIXO BAIXO A')   # Sistemas em ordem de nome: o Dreamcast é o primeiro
    espero('ocultar o sistema pelo L2', c.lida(), ['oculto\tdreamcast'])
    c.roda('R1 BAIXO R1 R1 R1 A B'); espero('jogos, saves e coleções intactos', c.resumo(), antes)
    a = c.abas()
    for k in ('inicio', 'favoritos', 'colecoes', 'sistemas'): espero(f'sistema oculto depois de reiniciar: {k}', a[k], sem(c.jogos, 'dreamcast'))
    espero('sistema oculto depois de reiniciar: salvos', a['salvos'], ['gba/Um.gba'])
    c.pref(ocultos=1); a = c.abas()
    for k in ('inicio', 'favoritos', 'colecoes', 'sistemas'): espero(f'Mostrar ocultos: {k}', a[k], sorted(c.jogos))
    espero('Mostrar ocultos: salvos', a['salvos'], sorted(DOIS + ['gba/Um.gba'])); c.fim()
def homonimos():
    c = Cartao()
    c.roda('R1 A BAIXO L2 ' + 'BAIXO ' * 4 + 'A')
    espero('ocultar um de dois disc.gdi grava o caminho completo', c.lida(), ['oculto\t' + DOIS[1]])
    a = c.abas()
    for k in ('inicio', 'favoritos', 'colecoes', 'sistemas'): espero(f'só ele some: {k}', a[k], sem(c.jogos, DOIS[1]))
    espero('só ele some: salvos', a['salvos'], sorted([DOIS[0], 'gba/Um.gba'])); c.fim()
def precedencia():
    c = Cartao(); c.classe(('oculto', 'dreamcast'), ('visivel', DOIS[0]))
    espero('jogo visível em sistema oculto', c.abas()['sistemas'], sem(c.jogos, DOIS[1]))
    c.classe(('visivel', DOIS[0])); c.roda('R1 L2 BAIXO BAIXO A')
    espero('ocultar o sistema vale para todos os jogos dele', (c.lida(), c.abas()['sistemas']), (['oculto\tdreamcast'], sem(c.jogos, 'dreamcast')))
    c.fim()
def classificacao():
    c = Cartao()   # três sistemas: Dreamcast, Game Boy Advance, Nintendo 64
    c.roda('R1 BAIXO BAIXO A L2 ' + 'BAIXO ' * 3 + 'A')        # Mario Kart 64 - Amped Up: era Experimental, pelo sistema
    c.roda('R1 BAIXO BAIXO A BAIXO L2 ' + 'BAIXO ' * 3 + 'A')  # Mario Kart 64 (USA): era Compatível, pela exceção
    espero('exceção do Mario Kart 64 só no jogo certo', c.lida(), ['compativel\tn64/Mario Kart 64 - Amped Up.z64', 'experimental\tn64/Mario Kart 64 (USA).z64'])
    c.roda('R1 BAIXO BAIXO A L2 ' + 'BAIXO ' * 3 + 'A'); c.roda('R1 BAIXO BAIXO A BAIXO L2 ' + 'BAIXO ' * 3 + 'A')
    espero('voltar ao padrão tira a linha', c.lida(), [])
    c.roda('R1 L2 BAIXO A'); espero('classificar o sistema', c.lida(), ['compativel\tdreamcast'])
    c.fim()
def erro_cartao():
    c = Cartao(); arq = c.J + '/.m27/classificacao'; os.mkdir(arq)   # ler uma pasta dá erro de verdade, e não "não existe"
    a = c.abas()['sistemas']; c.roda('R1 L2 BAIXO BAIXO A')
    espero('erro de leitura: mostra tudo e não regrava', (a, os.path.isdir(arq), os.listdir(arq)), (sorted(c.jogos), True, [])); c.fim()
    c = Cartao(); c.classe(('oculto', 'gba/Um.gba')); antes = open(c.J + '/.m27/classificacao').read(); d = c.J + '/.m27'; os.chmod(d, 0o555)
    c.roda('R1 L2 BAIXO BAIXO A'); os.chmod(d, 0o755)
    espero('erro de gravação: a escolha anterior fica', open(c.J + '/.m27/classificacao').read(), antes); c.fim()
def volta_do_jogo():
    c = Cartao(); c.classe(('visivel', DOIS[0]))
    # o jogo aberto é o último dos recentes; ao ocultar com ele selecionado, a seleção tem de cair em outro que exista
    espero('ocultar o selecionado, no fim da lista', c.roda('R1 R1 ' + 'BAIXO ' * 6 + 'L2 ' + 'BAIXO ' * 3 + 'A A A VOLTOU'), ['gba/Um.gba'])
    c.classe(); espero('ocultar o último jogo à vista do sistema volta para Sistemas', c.roda('R1 A ' + ('L2 ' + 'BAIXO ' * 4 + 'A ') * 2 + 'A A A VOLTOU'), ['gba/Dois.gba'])
    c.classe(('oculto', 'gba/Um.gba')); c.pref(ocultos=1)
    passos = 'R1 R1 ' + 'BAIXO ' * 5 + 'A A VOLTOU START BAIXO BAIXO BAIXO A ' + 'BAIXO ' * 5 + 'A B B A A VOLTOU'
    r = c.roda(passos); espero('desligar Mostrar ocultos com o oculto selecionado', (r[:1], len(r), 'gba/Um.gba' in r[1:]), (['gba/Um.gba'], 2, False)); c.fim()
def menu_cfg():
    c = Cartao(); shutil.copy(P + '/sistema/etc/m27/menu-enxuto.cfg', c.W + '/etc/')
    def cfg():
        env = dict(os.environ, M27_JOGOS=c.J, M27_CONF=c.W + '/etc', M27_NUCLEOS=c.W + '/nucleos', M27_SYS=c.W + '/sys', M27_TMP=c.W + '/tmp', M27_SOM='/nada')
        return 'menu-enxuto.cfg' in subprocess.run(['qemu-arm', '-L', '/usr/arm-linux-gnueabihf', LANC, '--foto', c.t, 'A', 'A'], env=env, capture_output=True, text=True).stdout
    a = cfg(); c.pref(menu_completo=1); espero('menu enxuto por padrão; Menu completo tira', (a, cfg()), (True, False)); c.fim()

casos = [padrao, sistema_oculto, homonimos, precedencia, classificacao, erro_cartao, volta_do_jogo, menu_cfg]
with ThreadPoolExecutor(4) as e:
    for f, r in [(f, e.submit(f)) for f in casos if not sys.argv[1:] or f.__name__ in sys.argv[1:]]: r.result()
print('\n'.join(linhas)); print('falhas:', len(erros)); sys.exit(bool(erros))
