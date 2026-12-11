#!/usr/bin/env python3
# Extrai UM membro de um ZIP remoto por leitura parcial (HTTP Range), sem baixar o arquivo inteiro.
# Uso: python3 -I tools/te_zip_remoto.py URL MEMBRO SAIDA   (MEMBRO "-" lista os nomes). O CRC do ZIP é conferido.
import io, sys, urllib.request, zipfile, hashlib
URL = sys.argv[1]; member = sys.argv[2]; out = sys.argv[3]
class R(io.RawIOBase):
    def __init__(s, url):
        s.url = url; s.pos = 0
        req = urllib.request.Request(url, method='HEAD')
        with urllib.request.urlopen(req) as r: s.url = r.geturl(); s.size = int(r.headers['Content-Length'])
    def seekable(s): return True
    def readable(s): return True
    def tell(s): return s.pos
    def seek(s, off, wh=0):
        s.pos = off if wh == 0 else (s.pos + off if wh == 1 else s.size + off); return s.pos
    def readinto(s, b):
        n = min(len(b), s.size - s.pos)
        if n <= 0: return 0
        req = urllib.request.Request(s.url, headers={'Range': 'bytes=%d-%d' % (s.pos, s.pos + n - 1)})
        with urllib.request.urlopen(req) as r: d = r.read()
        b[:len(d)] = d; s.pos += len(d); return len(d)
f = io.BufferedReader(R(URL), buffer_size=8 << 20)
z = zipfile.ZipFile(f)
names = z.namelist()
if member == '-': print('\n'.join(names)); sys.exit(0)
info = z.getinfo(member); print(member, info.file_size, hex(info.CRC))
h = hashlib.sha256()
with z.open(member) as src, open(out, 'wb') as dst:
    while True:
        c = src.read(8 << 20)
        if not c: break
        dst.write(c); h.update(c)
print('sha256', h.hexdigest())
