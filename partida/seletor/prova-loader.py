#!/usr/bin/env python3
"""prova-loader.py CARTAO.img [kernel boot recovery]: roda o carregador do próprio cartão (pip install unicorn) e vê se ele aceita as partições
de partida. Só a leitura do cartão, a cópia de memória e o texto são imitados; as contas e as somas são as dele."""
import struct, sys
from unicorn import *
from unicorn.arm_const import *
f = open(sys.argv[1], "rb"); f.seek(0, 2); FIM = f.tell() // 512; f.seek(0)
CHAVE = bytes.fromhex("7C4E0304550509072D2C7B38170D1711")   # pública, a mesma em todos os aparelhos Rockchip
def rc4(d):
    s = list(range(256)); j = 0; o = bytearray()
    for i in range(256): j = (j + s[i] + CHAVE[i % 16]) & 255; s[i], s[j] = s[j], s[i]
    i = j = 0
    for c in d: i = (i + 1) & 255; j = (j + s[i]) & 255; s[i], s[j] = s[j], s[i]; o.append(c ^ s[(s[i] + s[j]) & 255])
    return bytes(o)
def ler(s, n): f.seek(s * 512); return f.read(n * 512)
cod = b"".join(rc4(ler(64 + i, 1)) for i in range(256))
BASE, LE, CMP, COPIA, ZERA, TEXTO, ABRE = 0x10000000, 0x5234, 0x5564, 0x5524, 0x5520, 0x5574, 0x1be38
SOBE = 0x1b614   # abre o Linux; daqui em diante já é o seletor
assert cod[0x1c118:0x1c124] == b"KRNLANDROID!", "outro carregador: os enderecos desta prova nao valem"
def prova(nome, lba, dest):
    u = Uc(UC_ARCH_ARM, UC_MODE_ARM); u.mem_map(BASE, 0x40000); u.mem_write(BASE, cod)
    u.mem_map(0, 0x4000); u.mem_write(0, cod[0x3b8c:0x3b8c + 0x4000])   # a parte que ele copia para a SRAM; tem a tabela do CRC
    u.mem_map(0x60000000, 0x20000000); u.mem_map(0x20000000, 0x100000)
    u.mem_write(0x6009ac60, b'\x80')   # começo do enchimento do SHA-1, dado que ele prepara ao ligar
    r = {"fim": None, "lido": 0}
    R = lambda n: u.reg_read(UC_ARM_REG_R0 + n)
    def h(u, a, t, _):
        a -= BASE; v = 0
        if a == LE:
            s, b, n = R(0), R(1), R(2); r["lido"] += n
            if r["lido"] > 65536: r["fim"] = "leitura sem fim, por cima da memoria"; return u.emu_stop()
            u.mem_write(b, ler(s, n))
        elif a == COPIA: u.mem_write(R(0), bytes(u.mem_read(R(1), R(2)))) if R(2) else None; v = R(0)
        elif a == ZERA: u.mem_write(R(0), bytes(R(2) or 0)) if R(2) else None; v = R(0)
        elif a == CMP: x, y = (bytes(u.mem_read(R(i), R(2))) for i in (0, 1)); v = int(x != y)
        elif a == TEXTO: print("   loader:", bytes(u.mem_read(R(0), 60)).split(b"\0")[0].decode("latin1").strip())
        elif a == SOBE: r["fim"] = "abriu"; r["em"] = R(0); return u.emu_stop()
        else: return
        u.reg_write(UC_ARM_REG_R0, v); u.reg_write(UC_ARM_REG_PC, u.reg_read(UC_ARM_REG_LR))
    for e in (LE, COPIA, ZERA, CMP, TEXTO, SOBE): u.hook_add(UC_HOOK_CODE, h, begin=BASE + e, end=BASE + e)
    ctx, pilha = 0x68000000, 0x67000000
    u.mem_write(ctx + 48, b"CMDLINE initrd=0x62000000,0x00800000 fim\0"); u.mem_write(pilha, struct.pack("<I", pilha + 64))
    u.reg_write(UC_ARM_REG_SP, pilha); u.reg_write(UC_ARM_REG_LR, BASE + 0x3fff0)
    for i, v in enumerate((ctx, dest, lba)): u.reg_write(UC_ARM_REG_R0 + i, v)
    try: u.emu_start(BASE + ABRE, BASE + 0x3fff0)
    except UcError as e: r["fim"] = f"{e} em {u.reg_read(UC_ARM_REG_PC) - BASE:#x}"
    if r["fim"] is None:
        v = u.reg_read(UC_ARM_REG_R0); r["fim"] = "aceitou" if v == 0 else f"recusou ({v - (1 << 32)})"
    d = ler(lba, 1); certo = r["fim"] == ("abriu" if d[:4] == b"ANDR" else "aceitou")
    if certo and d[:4] == b"KRNL":
        n = struct.unpack("<I", d[4:8])[0]; certo = bytes(u.mem_read(dest, n)) == ler(lba, n // 512 + 2)[8:8 + n]
    print("ok   " if certo else "FALHA", nome, r["fim"], r["lido"], "setores"); return certo
T = {"kernel": (24576, 0x60408000), "boot": (49152, 0x62000000), "recovery": (81920, 0x60408000)}
sys.exit(not all([prova(n, *T[n]) for n in sys.argv[2:] or T]))
