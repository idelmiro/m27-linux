#!/usr/bin/env python3
"""Monta a imagem completa do M27 Linux para um cartão novo. Só lê e escreve arquivos; não toca em nenhum dispositivo.

  montar-imagem.py BASE PARTIDA SISTEMA.sqfs SAIDA.img

BASE: qualquer imagem do M27 que já liga no console. Dela vêm só o loader da Rockchip e o parameter (setores 0 a 16383).
PARTIDA: pasta com kernel.img, boot.img e recovery.img, feitos por partida/compilar.sh.
Setores: 64 loader, 8192 parameter, 24576 kernel, 49152 boot, 81920 recovery, 1597440 sistema (ext4), 2646016 jogos.
A área de jogos não vai na imagem: a primeira partida a cria em exFAT, do tamanho do cartão (m27-area e m27-preparar).
Até lá a tabela do setor 0 fica vazia, para o Windows não oferecer formatar um cartão que ainda não foi preparado."""
import os, shutil, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "../partida/seletor"))
from juntar import krnl
base, partida, sistema, saida = sys.argv[1:]
S = 512; MISC, K, B, R, FIM_R, SIS, U = 16384, 24576, 49152, 81920, 139264, 1597440, 2646016
os.environ["PATH"] += ":/usr/sbin:/sbin"; le = lambda n: open(os.path.join(partida, n), "rb").read()
with open(base, "rb") as f: ini = bytearray(f.read(MISC * S))
assert len(ini) == MISC * S and ini[8192 * S:8192 * S + 4] == b"PARM", "a base nao tem o parameter"
assert b"0x00100000@0x00184000(system),-@0x00284000(user)" in ini[8192 * S:8200 * S], "tabela de particoes inesperada"
ini[:S] = bytes(510) + b"\x55\xaa"
ini += bytes((FIM_R - MISC) * S)
for a, fim, n in ((K, B, "kernel.img"), (B, R, "boot.img"), (R, FIM_R, "recovery.img")):
    d = le(n); assert len(d) <= (fim - a) * S, n + " nao cabe"
    if n == "recovery.img": assert d[:8] == b"ANDROID!", n
    else: assert d[:4] == b"KRNL" and krnl(d[8:-4]) == d, "CRC de " + n
    ini[a * S:a * S + len(d)] = d
with tempfile.TemporaryDirectory(dir=os.path.dirname(os.path.abspath(saida))) as t:
    r = t + "/raiz"; os.mkdir(r); os.chmod(r, 0o755)
    shutil.copyfile(sistema, r + "/m27-jogos.sqfs")
    open(r + "/.m27-sistema", "w").write("Particao do sistema do M27 Linux. Os jogos ficam na outra.\n"); open(r + "/preparar", "w").close()
    for f in os.listdir(r): os.chmod(r + "/" + f, 0o644); os.utime(r + "/" + f, (0, 0))
    os.utime(r, (0, 0))
    with open(t + "/s", "wb") as f: f.truncate((U - SIS) * S)
    subprocess.run(["mke2fs", "-q", "-F", "-t", "ext4", "-L", "M27SIS", "-b", "4096", "-I", "256", "-i", "65536", "-J", "size=8", "-E", "lazy_itable_init=0,lazy_journal_init=0,root_owner=0:0,hash_seed=4d323700-0000-4000-8000-000000000021", "-m", "0", "-U", "4d323700-0000-4000-8000-000000000020", "-d", r, t + "/s"], check=True)
    subprocess.run(["e2fsck", "-fn", t + "/s"], check=True, stdout=subprocess.DEVNULL)
    with open(saida, "wb") as o, open(t + "/s", "rb") as u:
        o.write(ini); o.seek(SIS * S); shutil.copyfileobj(u, o, 4 << 20); o.truncate(U * S)
print(saida, os.path.getsize(saida), "bytes")
