#!/usr/bin/env python3
import hashlib,json,os,pathlib,struct,subprocess,sys,tempfile
sha=lambda b: hashlib.sha256(b).hexdigest()
with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp); mods=root/"installed"; (mods/"x").mkdir(parents=True)
    manifest=mods/"x"/"mod.json"
    m=b'{"id":"x","options":[{"id":"on","patches":[]}]}'
    manifest.write_bytes(m)
    data=root/"ct_assets.dat"
    base=b"CTAS"+struct.pack("<II",3,1)+struct.pack("<IIII",37,0,28,1)+b"\x12"
    data.write_bytes(base)
    droot=root/"mods"; droot.mkdir()
    diff=droot/"x=on.ctmd"
    payload=b"CTMD"+struct.pack("<IIIII",1,1,37,0,1)+hashlib.sha256(b"\x12").digest()+struct.pack("<IIII",1,1,0,1)+b"\x34"
    diff.write_bytes(payload)
    side=diff.with_suffix(".ctmd.json")
    meta={"formato":"trsctmd/1","gerador":"ctmodmotor-r02c-1","selecao":"x=on","base_sha256":sha(base),"manifestos":{"x":sha(m)},"ctmd_sha256":sha(payload)}
    def write(v=meta): side.write_text(json.dumps(v),encoding="utf-8")
    env=dict(os.environ,CT_MODS="x=on",CT_MODS_DIR=str(mods),CT_MODS_DADOS=str(droot),CT_MODS_REQUIRE_CTMD="1")
    def check(rc,byte=18,**changes):
        subprocess.run([sys.argv[1],str(data),str(rc),str(byte)],env=dict(env,**changes),check=True)
        assert data.read_bytes()==base
    check(0,CT_MODS="")
    check(-1)
    write(); check(1,52)
    manifest.write_bytes(m+b" "); check(-1); manifest.write_bytes(m)
    diff.write_bytes(payload[:-1]+b"\x55"); check(-1); diff.write_bytes(payload)
    write(dict(meta,base_sha256="0"*64)); check(-1)
    write(dict(meta,gerador="future")); check(-1)
    write(dict(meta,gerador="ctmodmotor-r02b-1")); check(-1)
    write(dict(meta,selecao="x=off")); check(-1)
    write(); check(-1,CT_MODS_DIR="")
    side.unlink(); check(-1)
    write(); check(1,52)
    def malformed(blob):
        diff.write_bytes(blob)
        write(dict(meta,ctmd_sha256=sha(blob)))
        check(-1)
    entry=payload[12:]
    malformed(payload+b"extra")
    malformed(b"CTMD"+struct.pack("<II",1,2)+entry+entry)
    malformed(payload[:56]+struct.pack("<I",0xffffffff)+payload[60:])
    malformed(payload[:60]+struct.pack("<I",2)+payload[64:])
    malformed(payload[:68]+struct.pack("<I",0)+payload[72:])
    diff.write_bytes(payload); write(); check(1,52)
print("18 controles de proveniencia e estrutura CTMD C: OK")
