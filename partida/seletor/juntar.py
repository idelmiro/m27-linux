#!/usr/bin/env python3
"""juntar.py SELETOR.bin ZIMAGE DTB PASTA: monta o que vai nas partições de partida.

  kernel.img     partição kernel (setor 24576): KRNL com o seletor e o Linux
  boot.img       partição boot (setor 49152): KRNL com um ramdisk vazio; o loader exige um, o Linux não o usa.
                 Ele lê 2040 bytes e depois "tamanho - 2040": com menos que isso a conta dá negativa, ele lê o cartão
                 inteiro por cima da memória e o console não liga. Por isso os zeros até 64 KiB
  recovery.img   partição recovery (setor 81920): o mesmo Linux no formato que o loader abre no modo de recuperação
  linux.bin      zImage + dtb, para abrir pela RAM com o m27atual"""
import gzip, hashlib, os, struct, sys
KERNEL, RAMDISK, PAG = 0x60408000, 0x62000000, 0x4000
TAB = []
for i in range(256):
    c = i << 24
    for _ in range(8): c = ((c << 1) ^ 0x04C10DB7 if c & 0x80000000 else c << 1) & 0xFFFFFFFF
    TAB.append(c)
def krnl(d):
    if len(d) < 4096: sys.exit(f"{len(d)} bytes: o loader nao abre um KRNL tao pequeno")
    c = 0
    for x in d: c = ((c << 8) & 0xFFFFFFFF) ^ TAB[(c >> 24) ^ x]
    return b"KRNL" + struct.pack("<I", len(d)) + d + struct.pack("<I", c)
al = lambda b, n=4096: b.ljust(-(-len(b) // n) * n, b"\0")
def android(k, r):
    """Imagem de partida do Android, como a da recuperação de fábrica: o id é um SHA-1 que inclui o cabeçalho."""
    I = lambda *v: struct.pack(f"<{len(v)}I", *v)
    resto = I(0x60088000, PAG, 0, 0) + bytes(16 + 512)
    h = hashlib.sha1(k + I(len(k)) + r + I(len(r)) + I(0) + resto).digest()
    cab = b"ANDROID!" + I(len(k), KERNEL, len(r), RAMDISK, 0, 0x60f00000) + resto + h + bytes(12)
    return al(cab, PAG) + al(k, PAG) + al(r, PAG)
def main():
    s, z, d = (open(a, "rb").read() for a in sys.argv[1:4]); p = sys.argv[4]; os.makedirs(p, exist_ok=True)
    assert s[4:12] == b"M27SELv2" and len(s) <= 4096
    lin = al(z + d); s = bytearray(al(s)); struct.pack_into("<2I", s, 12, 4096, len(lin))
    corpo = bytes(s) + lin
    nome = b"TRAILER!!!\0"
    vazio = b"070701" + b"".join(b"%08X" % v for v in [0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, len(nome), 0]) + nome
    ram = gzip.compress(al(al(vazio, 4), 512), 9, mtime=0)
    for n, b, limite in (("kernel.img", krnl(corpo), 12 << 20), ("boot.img", krnl(al(ram, 65536)), 16 << 20), ("recovery.img", android(corpo, ram), 28 << 20), ("linux.bin", z + d, 0x1700000)):
        if len(b) > limite: sys.exit(f"{n} nao cabe: {len(b)} de {limite}")
        open(os.path.join(p, n), "wb").write(b); print(n, len(b), hashlib.sha256(b).hexdigest())
if __name__ == "__main__": main()
