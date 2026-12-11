#!/usr/bin/env python3
"""Exercise the actual native loader using tiny, non-game CTAS/CTMD fixtures."""
import hashlib, json, os, pathlib, struct, subprocess, sys, tempfile
checks=0
def ck(x):
    global checks
    if not x: raise AssertionError(f'trace check {checks+1}')
    checks+=1
sha=lambda b: hashlib.sha256(b).hexdigest()
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp); data=root/'ct_assets.dat'; mods=root/'installed'; droot=root/'mods'; droot.mkdir(); mods.mkdir()
    original=b'\x12\x23'; base=b'CTAS'+struct.pack('<II',3,1)+struct.pack('<IIII',37,0,28,2)+original; data.write_bytes(base)
    env=dict(os.environ,CT_MODS_DIR=str(mods),CT_MODS_DADOS=str(droot),CT_MODS_REQUIRE_CTMD='0',CT_TE_STATE_PROBE_FRAME='12')
    def write_mod(token, pos, val, strict=False, manifest_extra=b''):
        mid=token.split('=')[0]; folder=mods/mid; folder.mkdir(exist_ok=True)
        man=b'{"id":"'+mid.encode()+b'","options":[{"id":"on","patches":[]}]}'+manifest_extra
        (folder/'mod.json').write_bytes(man)
        p=b'CTMD'+struct.pack('<IIIII',1,1,37,0,2)+hashlib.sha256(original).digest()+struct.pack('<IIII',2,1,pos,1)+bytes([val]); f=droot/(token+'.ctmd');f.write_bytes(p)
        if strict:
            f.with_suffix('.ctmd.json').write_text(json.dumps(dict(formato='trsctmd/1',gerador='ctmodmotor-r02c-1',selecao=token,base_sha256=sha(base),manifestos={mid:sha(man)},ctmd_sha256=sha(p))))
        return f
    def run(selection,rc,first,**kw):
        e=dict(env,CT_MODS=selection,**kw)
        if e.get('CT_TE_STATE_PROBE_FRAME')=='off': e.pop('CT_TE_STATE_PROBE_FRAME')
        a=subprocess.run([sys.argv[1],str(data),str(rc),str(first)],env=e,check=True,text=True,capture_output=True)
        ck(data.read_bytes()==base);return a.stdout.strip().splitlines()[-1]
    empty=run('',0,18);ck(len(empty)==64);ck(empty==run('',0,18));ck(run('',0,18,CT_TE_STATE_PROBE_FRAME='off')=='refused')
    f=write_mod('a=on',0,52);write_mod('b=on',1,67)
    a=run('a=on',1,52);ck(a!=empty);ck(a==run('a=on',1,52))
    ab=run('a=on,b=on',2,52);ba=run('b=on,a=on',2,52);ck(ab!=ba);ck(ab==run('a=on,b=on',2,52))
    write_mod('a=on',0,53);ck(a!=run('a=on',1,53))
    write_mod('a=on',0,52,True);strict=run('a=on',1,52,CT_MODS_REQUIRE_CTMD='1');ck(len(strict)==64)
    write_mod('a=on',0,52,True,b' ');ck(strict!=run('a=on',1,52,CT_MODS_REQUIRE_CTMD='1'))
    f.write_bytes(b'bad');ck(run('a=on',-1,18)=='refused');ck(run('a=on',-1,18,CT_MODS_REQUIRE_CTMD='1')=='refused')
print(f'DEV05.15 mod trace: {checks} checks passed (plus C subprocess assertions)')
