# pagina.py pagina.html sistemas.conf SAIDA: põe na página os nomes e formatos dos sistemas
import json,sys
h=open(sys.argv[1],encoding='utf-8').read(); m='{/*SISTEMAS*/}'; assert h.count(m)==1
l=[x.rstrip('\n').split('|') for x in open(sys.argv[2],encoding='utf-8') if '|' in x and x[0]!='#']
open(sys.argv[3],'w',encoding='utf-8').write(h.replace(m,json.dumps({x[0]:[x[2],x[5].split(',')] for x in l},ensure_ascii=False)))
