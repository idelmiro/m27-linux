#!/usr/bin/env python3
"""Prova do seletor no QEMU: põe valores nos registradores de mentira e vê qual Linux ele abre."""
import os, struct, subprocess, sys, tempfile
A = os.path.dirname(os.path.abspath(__file__)); T = tempfile.mkdtemp(); C = "arm-linux-gnueabihf-"
sys.path.insert(0, A); import juntar
def asm(fonte, out, *mais):
    subprocess.check_call([C + "gcc", "-march=armv7-a+fp", "-nostdlib", "-Wl,--build-id=none", "-static", "-Wl,-Ttext=0", *mais, fonte, "-o", out + ".elf"])
    subprocess.check_call([C + "objcopy", "-O", "binary", "-j", ".text", out + ".elf", out])
def carga(l):   # um "Linux" que escreve a letra dele e se o seletor marcou a tentativa
    open(T + "/p.S", "w").write(f""".arm
ldr r0,=0x10009000
mov r1,#'{l}'
str r1,[r0]
ldr r2,=0x6e004044
ldr r3,[r2]
ldr r4,=0x4d323754
cmp r3,r4
moveq r1,#'T'
movne r1,#'-'
str r1,[r0]
1: b 1b
"""); asm(T + "/p.S", T + "/" + l); return open(T + "/" + l, "rb").read()
cartao, ram = carga("C"), carga("R"); asm(A + "/seletor.S", T + "/s", "-DTESTE", "-x", "assembler-with-cpp")
sys.argv = ["", T + "/s", T + "/C", os.devnull, T + "/o"]; juntar.main()
corpo = open(T + "/o/kernel.img", "rb").read()[8:-4]; open(T + "/k", "wb").write(corpo); ruim = 0
rec = open(T + "/o/recovery.img", "rb").read(); assert rec[0x4000:0x4000 + len(corpo)] == corpo
for nome, reg, gpio, tem, esp in (("ligou na chave", 0, 1, 0, "CT"), ("ligou com L2 apertado", 0, 0, 0, "CT"), ("reiniciou", 7, 1, 0, "CT"),
        ("travou", 0x4d323754, 1, 0, "CT"), ("sinal das versoes 1.x", 0x4d323741, 1, 0, "CT"), ("imagem na RAM", 0x4d323752, 1, 1, "RT"), ("sinal da RAM sem imagem", 0x4d323752, 1, 0, "CT")):
    regs = bytearray(0x50000); struct.pack_into("<I", regs, 0x4044, reg); struct.pack_into("<I", regs, 0xa050, gpio); open(T + "/r", "wb").write(regs)
    im = bytearray(0x2000)
    if tem: struct.pack_into("<II", im, 0, 0x4d323752, 4096); im[0x1000:0x1000 + len(ram)] = ram
    open(T + "/i", "wb").write(im)
    c = ["timeout", "3", "qemu-system-arm", "-M", "vexpress-a9", "-m", "512M", "-nographic", "-monitor", "none", "-serial", "stdio"]
    for f, e in (("k", 0x60408000), ("r", 0x6e000000), ("i", 0x7d800000)): c += ["-device", f"loader,file={T}/{f},addr={e:#x},force-raw=on"]
    o = subprocess.run(c + ["-device", "loader,addr=0x60408000,cpu-num=0"], capture_output=True).stdout.decode(errors="replace").strip()
    ruim += o != esp; print("ok  " if o == esp else "ERRO", nome, repr(o))
sys.exit(ruim)
