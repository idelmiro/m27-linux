# q.py CARTAO.img SAIDA [segundos] [cmdline extra]: abre a imagem do cartão no QEMU e segue os passos de SAIDA/passos.
# KERNEL = zImage feito com a config do console mais qemu.config; RAIZ = raiz.cpio da partida. Ver docs/COMPILAR.md.
import subprocess,socket,json,time,sys,os
disco,P=sys.argv[1:3]; lim=int(sys.argv[3]) if len(sys.argv)>3 else 150; mais=sys.argv[4] if len(sys.argv)>4 else ''
os.makedirs(P,exist_ok=True); KERNEL,RAIZ=os.environ['KERNEL'],os.environ['RAIZ']
part='blkdevparts=mmcblk0:4M@8M(misc),12M(kernel),16M(boot),28M(recovery),64M(backup),128M(cache),512M(userdata),4M(metadata),4M(kpanic),512M(system),-(user)'
for x in('qmp','h','s.log'):
    if os.path.exists(P+'/'+x): os.unlink(P+'/'+x)
q=subprocess.Popen(["qemu-system-arm","-M","virt,highmem=off","-cpu","cortex-a15","-smp","3","-m","512","-kernel",KERNEL,"-accel","tcg,thread=multi","-initrd",RAIZ,"-append","console=ttyAMA0 loglevel=7 printk.devkmsg=on "+part+" "+mais,
"-device","sdhci-pci","-device","sd-card,drive=d","-drive","file="+disco+",format=raw,if=none,id=d","-device","virtio-gpu-pci,xres=600,yres=1024","-display","none","-serial","file:"+P+"/s.log",
"-device","virtio-serial-pci","-chardev","socket,id=h,path="+P+"/h,server=on,wait=off","-device","virtconsole,chardev=h","-qmp","unix:"+P+"/qmp,server=on,wait=off"])
time.sleep(5); s=socket.socket(socket.AF_UNIX); s.connect(P+"/qmp"); f=s.makefile("rw")
def c(e,**a):
    f.write(json.dumps({"execute":e,"arguments":a})+"\n"); f.flush()
    while True:
        r=json.loads(f.readline())
        if 'return' in r or 'error' in r: return r
f.readline(); c("qmp_capabilities"); t0=time.time()
h=socket.socket(socket.AF_UNIX); h.connect(P+"/h"); h.settimeout(.3)
def ler(t):
    b=b''; fim=time.time()+t
    while time.time()<fim:
        try: b+=h.recv(65536)
        except TimeoutError: pass
    return b.decode(errors='replace')
def log(): return open(P+"/s.log",errors="replace").read()
def sh(l,t=2):
    h.sendall(l.encode()+b"\n"); print('$',l,'\n'+ler(t),flush=True)
def foto(n):
    c("screendump",filename=f"{P}/{n}.ppm"); time.sleep(.3); subprocess.run(["convert",f"{P}/{n}.ppm","-rotate","-90","-resize","50%",f"{P}/{n}.png"]); os.unlink(f"{P}/{n}.ppm")
def esperar(txt,t):
    fim=time.time()+t
    while time.time()<fim and txt not in log(): time.sleep(.5)
    print(f'[{time.time()-t0:.0f} s] "{txt}":', 'ok' if txt in log() else 'NÃO VEIO',flush=True)
try:
    for l in open(P+'/passos'):
        l=l.rstrip('\n')
        if not l: continue
        a,_,b=l.partition(' ')
        if time.time()-t0>lim: print('tempo esgotado'); break
        if a=='sh': sh(b)
        elif a=='shl': sh(b,8)
        elif a=='foto': foto(b)
        elif a=='dorme': ler(float(b))
        elif a=='espera': esperar(b,90)
        elif a=='tecla': h.sendall(f"echo '{b}' >&3\n".encode()); ler(1.2)
finally: q.terminate(); q.wait()
