#!/usr/bin/env python3
"""Baixa as fontes do Buildroot para hosts que esta rede permite, sempre conferindo o sha256 do Buildroot.
uso: baixar.py info.json PASTA_BUILDROOT PASTA_DL   (info.json = make show-info)"""
import concurrent.futures as cf, glob, hashlib, json, os, subprocess, sys
info, br, dl = json.load(open(sys.argv[1])), sys.argv[2], sys.argv[3]
hosts = ("github.com", "files.pythonhosted.org", "gitlab.com")
itens = {}
for k, v in info.items():
    for x in v.get("downloads", []):
        d = v.get("dl_dir") or k.replace("host-", "")
        itens[(d, x["source"])] = x["uris"]
somas = {}
for h in glob.glob(br + "/package/**/*.hash", recursive=True) + glob.glob(br + "/linux/*.hash"):
    for l in open(h):
        p = l.split()
        if len(p) == 3 and p[0] in ("sha256", "sha512", "sha1", "md5"):
            somas.setdefault(p[2], {})[p[0]] = p[1]
def um(it):
    (d, f), uris = it
    alvo = f"{dl}/{d}/{f}"
    s = somas.get(f, {})
    if os.path.exists(alvo): return None
    urls = [f"https://tarballs.nixos.org/{a}/{s[a]}" for a in ("sha256", "sha512") if a in s]
    for u in uris:
        u = u.split("+", 1)[1] if "+" in u else u
        if u.split("/")[2] in hosts and not u.endswith(".git"): urls.insert(0, u + "/" + f)
    os.makedirs(os.path.dirname(alvo), exist_ok=True)
    for u in urls:
        r = subprocess.run(["curl", "-fsSL", "--retry", "2", "-m", "300", "-o", alvo + ".p", u], capture_output=True)
        if r.returncode == 0:
            b = open(alvo + ".p", "rb").read()
            if any(hashlib.new(a, b).hexdigest() == h for a, h in s.items()):
                os.rename(alvo + ".p", alvo); return None
    if os.path.exists(alvo + ".p"): os.remove(alvo + ".p")
    return f"FALTA {d}/{f} {s.get('sha256', s)}"
with cf.ThreadPoolExecutor(8) as ex:
    for r in ex.map(um, itens.items()):
        if r: print(r)
