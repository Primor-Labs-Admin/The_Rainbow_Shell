"""Teste sintetico do ipsimport (sem ROM e sem hack reais): IPS montado na hora, ROM de zeros."""
import sys, os, tempfile, subprocess, hashlib
T = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools', 'ipsimport.py')
d = tempfile.mkdtemp()
rom = bytes(0x400000)
ips = b'PATCH' + (0x10).to_bytes(3,'big') + (3).to_bytes(2,'big') + b'abc' \
    + (0x500000).to_bytes(3,'big') + (0).to_bytes(2,'big') + (100).to_bytes(2,'big') + b'Z' + b'EOF'
open(d+'/r.sfc','wb').write(b'\0'*0x200 + rom); open(d+'/p.ips','wb').write(ips)
r = subprocess.run([sys.executable,'-I',T,'aplicar',d+'/r.sfc',d+'/p.ips',d+'/o.sfc'],capture_output=True,text=True)
assert r.returncode == 0, r.stdout + r.stderr
o = open(d+'/o.sfc','rb').read()
assert len(o) == 0x500000 + 100 and o[0x10:0x13] == b'abc' and o[0x500000:] == b'Z'*100
r = subprocess.run([sys.executable,'-I',T,'aplicar',d+'/r.sfc',d+'/p.ips',d+'/o2.sfc','--esperado','00'*20],capture_output=True,text=True)
assert r.returncode == 1 and not os.path.exists(d+'/o2.sfc')
r = subprocess.run([sys.executable,'-I',T,'aplicar',d+'/r.sfc',d+'/p.ips',d+'/r.sfc'],capture_output=True,text=True)
assert r.returncode == 1
print('ipsimport sintetico OK')
