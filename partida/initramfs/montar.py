#!/usr/bin/env python3
"""montar.py BUSYBOX M27CARREGANDO ADBD SAIDA.cpio: monta o ramdisk embutido no kernel."""
import os, struct, sys
A = os.path.dirname(os.path.abspath(__file__)); le = lambda c: open(c, "rb").read(); b = bytearray(); ino = 1
def por(nome, modo, dados=b"", dev=(0, 0)):
    global ino
    n = nome.encode() + b"\0"
    b.extend(b"070701" + b"".join(b"%08X" % c for c in [ino, modo, 0, 0, 1, 0, len(dados), 0, 0, *dev, len(n), 0]) + n); ino += 1
    b.extend(bytes(-len(b) % 4) + dados); b.extend(bytes(-len(b) % 4))
def propriedades(valores):
    """Área /dev/__properties__ do Android 4.4 (bionic): o adbd lê daqui se pode continuar como root.
    Só aceita nomes de dois pedaços (a.b) com o mesmo prefixo."""
    d = bytearray(20)                       # nó raiz, sem nome
    def no(nome, prop=0, dir_=0, filhos=0):
        pos, n = len(d), nome.encode()
        d.extend(struct.pack("<B3x4I", len(n), prop, 0, dir_, filhos) + n + b"\0"); d.extend(bytes(-len(d) % 4))
        return pos
    prox = 0                                # irmãos em árvore binária; em ordem (tamanho, nome), basta encadear pela direita
    for nome, valor in sorted(valores.items(), key=lambda x: (len(x[0]), x[0]), reverse=True):
        info, v = len(d), valor.encode()
        d.extend(struct.pack("<I92s", len(v) << 24, v) + nome.encode() + b"\0"); d.extend(bytes(-len(d) % 4))
        prox = no(nome.split(".")[1], info, prox)
    struct.pack_into("<I", d, 16, no("ro", filhos=prox))
    return (struct.pack("<4I", len(d), 0, 0x504F5250, 0xFC6ED0AB) + bytes(112) + bytes(d)).ljust(128 * 1024, b"\0")
busybox, carregando, adbd, saida = sys.argv[1:]
for d in "bin sbin dev proc sys run tmp root etc system system/bin".split(): por(d, 0o40755)
por("dev/console", 0o20600, dev=(5, 1)); por("dev/null", 0o20666, dev=(1, 3))
por("init", 0o100755, le(A + "/init")); por("etc/inittab", 0o100644, le(A + "/inittab"))
por("bin/busybox", 0o100755, le(busybox)); por("bin/m27carregando", 0o100755, le(carregando))
for n in sorted(os.listdir(A + "/sbin")): por("sbin/" + n, 0o100755, le(A + "/sbin/" + n))
por("system/bin/sh", 0o120777, b"/bin/busybox"); por("sbin/adbd", 0o100755, le(adbd))
por("etc/propriedades", 0o100644, propriedades({"ro.secure": "0", "ro.debuggable": "1"}))
por("TRAILER!!!", 0); b.extend(bytes(-len(b) % 512)); open(saida, "wb").write(b); print(saida, len(b))
