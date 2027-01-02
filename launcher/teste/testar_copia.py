#!/usr/bin/env python3
"""testar_copia.py [OUTRO_gfx.cpp] (com o mesmo gfx.h): copiar, filtrar e linha contra uma referência, no PC (com ASan e UBSan) e no ARM (qemu, opções do console).
Com OUTRO_gfx.cpp, testa também esse. Por fim estraga um deslocamento de cada vez e exige que o teste perceba."""
import os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
D = os.path.dirname(os.path.abspath(__file__)); SRC = os.path.join(D, '..', 'src'); T = tempfile.mkdtemp(prefix='copia-')
PC = ['g++', '-std=c++17', '-O1', '-g', '-w', '-fsanitize=address,undefined', '-fno-sanitize-recover=undefined', '-D_GLIBCXX_ASSERTIONS']
ARM = ['arm-linux-gnueabihf-g++', '-std=c++17', '-O3', '-ffast-math', '-w', '-mcpu=cortex-a9', '-mfpu=neon', '-mfloat-abi=hard', '-static']

def vigiado(t):
    """Depois de formar cada ponteiro de linha, confere se ele está dentro do vetor."""
    t, a = re.subn(r'(const uint8_t\* m = masc \?[^;]*;)', r'\1 if (m && (m < masc->m.data() || m > masc->m.data() + masc->m.size())) ponteirosFora++;', t)
    t, b = re.subn(r'(const uint32_t\* s = &b\.px[^;]*;)', r'\1 if (s < b.px.data() || s > b.px.data() + b.px.size()) ponteirosFora++;', t)
    t, c = re.subn(r'if \(cob\) cob \+= (\w+) - x0;', r'if (cob) { if (\1 > x1) ponteirosFora++; cob += \1 - x0; }', t)
    assert (a, b, c) == (3, 2 if 'reduzirFiltro(' in t else 1, 1), (a, b, c)
    return t

def roda(nome, texto, cc):
    p = os.path.join(T, re.sub(r'\W+', '-', nome)); os.mkdir(p); os.mkdir(p + '/src')
    os.symlink(os.path.realpath(os.path.join(SRC, '..', 'terceiros')), p + '/terceiros'); shutil.copy(os.path.join(SRC, 'gfx.h'), p + '/src')
    open(p + '/src/gfx.cpp', 'w').write(texto)
    subprocess.run(cc + ([] if 'reduzirFiltro(' in texto else ['-DSEM_REDUCOES']) + [f'-DGFX="{p}/src/gfx.cpp"', os.path.join(D, 'testar_copia.cpp'), '-o', p + '/t'], check=True)
    r = subprocess.run((['qemu-arm'] if cc is ARM else []) + [p + '/t'], capture_output=True, text=True)
    return nome, r.returncode, r.stdout, r.stderr

novo = open(os.path.join(SRC, 'gfx.cpp')).read(); casos = [('PC', vigiado(novo), PC), ('ARM', vigiado(novo), ARM)]
if len(sys.argv) > 1:
    o = open(sys.argv[1]).read(); casos += [('outro, PC', vigiado(o), PC), ('outro, ARM', vigiado(o), ARM)]
n0 = len(casos)
for i, (a, b) in enumerate([('m[x - mx] / 255', 'm[max(0, x - mx - 1)] / 255'), ('m ? m[i - mx]', 'm ? m[max(0, i - mx - 1)]'), ('m ? m[x - mx]', 'm ? m[max(0, x - mx - 1)]'),
                            ('s[i - x]', 's[max(0, i - x - 1)]'), ('0xFFFFFFFFu / n + 1;', '0xFFFFFFFFu / n;'), ('if (yb == v0) { la', 'if (yb >= 0) { la'), ('cob += xa - x0', 'cob += max(0, xa - x0 - 1)'),
                            ('= {x0 + a, x0 + b};', '= {x0 + max(0, a - 1), x0 + b};'), ('s + (a - x), s + (z - x), o + a', 's + (a - x), s + (z - x), o + min(a + 1, x1 - (z - a))'),
                            ('std::fill(d + a, d + b, cor);', 'std::fill(d + a, d + max(a, b - 1), cor);'), ('k.x != x0 || ', ''), ('k.y != y0 || ', ''), ('k.w != x1 - x0 || ', ''), ('k.h != y1 - y0 || ', ''), ('!std::equal(forma.begin(), forma.end(), k.forma.begin(), igual)', 'false'),
                            ('fim = j; }', 'fim = i + 1; }'), ('while (f < x1 && cob[f - x0] == 255) f++;', 'while (f < x1 && cob[f - x0]) f++;')]):
    assert novo.count(a) == 1, a
    casos.append((f'estragado {i + 1}: {b}', novo.replace(a, b), PC))
try:
    with ThreadPoolExecutor(max(4, (os.cpu_count() or 4) - 1)) as ex: res = list(ex.map(lambda c: roda(*c), casos))
finally: shutil.rmtree(T)
ruim = 0
for i, (n, cod, out, err) in enumerate(res):
    fim = ([l for l in out.splitlines() if l.startswith('TOTAL')] or ['nao terminou: ' + err[:300]])[0]
    if i == 0: print(out, end='')
    if i < 2: ok = cod == 0
    elif i < n0: ok = None
    else: ok = cod != 0 and fim.startswith('TOTAL')
    ruim += ok is False
    print({True: 'CERTO ', False: 'ERRADO', None: 'outro '}[ok], n, '->', fim)
sys.exit(ruim > 0)
