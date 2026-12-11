import sys, pathlib, tempfile, hashlib, os, fcntl, random, json
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'abalone/project'))
import rsave_bridge as b
import importar_srm as s
import save_rainbow_codec as c
P=pathlib.Path
checks=0
def check(x):
    global checks
    assert x
    checks+=1
def refuse(f):
    global checks
    try: f()
    except (OSError,ValueError,TypeError,KeyError,IndexError,AttributeError,OverflowError,RecursionError): checks+=1;return
    raise AssertionError('accepted invalid input')
def seal(d): d['conferencia']['valor']=c.selo(d);return b.json_bytes(d)
def page(payload,n):
    data=bytearray(s.SIZE);data[n*s.SPAN:(n+1)*s.SPAN]=payload;data[0x1ff0+n*2:0x1ff2+n*2]=s.checksum(payload).to_bytes(2,'little');data[0x1ff8+n*2:0x1ffa+n*2]=b'\x1b\xe4';return bytes(data)
rng=random.Random(556)
with tempfile.TemporaryDirectory() as temp:
    root=P(temp); source=root/'source';source.mkdir(); out=root/'rainbow';out.mkdir(); dest=root/'dest';dest.mkdir()
    base=source/'ct_sram.srm'; dbase=dest/'ct_sram.srm'
    for n in range(9):
        payload=rng.randbytes(c.CARGA)+bytes([0xff])*(c.SLOT-c.CARGA)
        pg=base if n<3 else P(str(base)+f'.page{n//3+1}');pg.write_bytes(page(payload,n%3));orig=pg.read_bytes()
        fname=b.export_rsave(source,n,b.sha(payload),out); raw=(out/fname).read_bytes()
        check(b.read_rsave(out,fname)[1][:c.SLOT]==payload);check(pg.read_bytes()==orig);check(b.inspect(out,fname)['sha']==b.sha(raw))
        refuse(lambda:b.export_rsave(source,n,b.sha(payload),out));refuse(lambda:b.export_rsave(source,n,'0'*64,out));check((out/fname).read_bytes()==raw)
        for target in range(9):
            path=dbase if target<3 else P(str(dbase)+f'.page{target//3+1}')
            old=page(bytes(c.SLOT),(target+1)%3);path.write_bytes(old)
            b.import_rsave(out,fname,b.sha(raw),dest,target,b.sha(old));new=path.read_bytes()
            check(s.valid(new,target%3) and s.valid(new,(target+1)%3));check(new[target%3*c.SLOT:(target%3+1)*c.SLOT]==payload)
            check(new[(target+1)%3*c.SLOT:((target+1)%3+1)*c.SLOT]==old[(target+1)%3*c.SLOT:((target+1)%3+1)*c.SLOT]);check((out/fname).read_bytes()==raw)
            refuse(lambda:b.import_rsave(out,fname,b.sha(raw),dest,target,b.sha(old)))
    p=out/'bad.rsave';d=json.loads(raw);d['rainbow']['extras']['new']=1;p.write_bytes(seal(d));refuse(lambda:b.read_rsave(out,p.name))
    d=json.loads(raw);d['jogo_salvo']['ouro']+=1;p.write_bytes(b.json_bytes(d));refuse(lambda:b.read_rsave(out,p.name))
    d=json.loads(raw);d['jogo_salvo']['equipe_ativa']=[0];p.write_bytes(seal(d));refuse(lambda:b.read_rsave(out,p.name))
    d=json.loads(raw);d['versao']=2;p.write_bytes(seal(d));refuse(lambda:b.read_rsave(out,p.name))
    p.write_bytes(b'{"versao":1,"versao":2}');refuse(lambda:b.read_rsave(out,p.name))
    p.write_bytes(b'x'*(b.MAX+1));refuse(lambda:b.read_rsave(out,p.name));p.unlink();p.symlink_to(out/fname);refuse(lambda:b.read_rsave(out,p.name))
    refuse(lambda:b.read_rsave(out,'../'+fname));refuse(lambda:b.import_rsave(out,fname,'0'*64,dest,0,None))
    lock=open(str(dbase)+'.lock','ab');fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB);refuse(lambda:b.import_rsave(out,fname,b.sha(raw),dest,0,None));lock.close()
print(f'DEV056 .rsave: {checks} checks passed; 81 transfers, 9 exports; synthetic only')
