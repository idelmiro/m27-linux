#!/usr/bin/env python3
"""Põe fontes e ícones dentro do programa."""
import os, sys
o = ['.section .rodata']
for i, a in enumerate(sys.argv[2:]):
    o += ['.balign 4', f'd{i}:', f'.incbin "{os.path.abspath(a)}"', f'f{i}:', f'n{i}: .asciz "{os.path.basename(a)}"']
o += ['.section .data.rel.ro,"aw"', '.balign 8', '.global EMBUTIDOS', 'EMBUTIDOS:']
P = '.long' if False else '.dc.a'
for i in range(len(sys.argv) - 2): o.append(f'{P} n{i}, d{i}, f{i}')
o += [f'{P} 0, 0, 0', '.section .note.GNU-stack,"",%progbits']
open(sys.argv[1], 'w').write('\n'.join(o) + '\n')
