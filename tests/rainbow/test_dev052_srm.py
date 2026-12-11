import sys, pathlib, tempfile, hashlib, os, fcntl
sys.path.insert(0,str(pathlib.Path(__file__).resolve().parents[1]/'abalone/project'))
from importar_srm import *

def make(slot, mark):
    b=bytearray(SIZE); off=slot*SPAN; b[off+20]=mark
    b[off+0x580:off+0x583]=bytes((0,1,255))
    b[0x1ff0+slot*2:0x1ff2+slot*2]=checksum(b[off:off+SPAN]).to_bytes(2,'little')
    b[0x1ff8+slot*2:0x1ffa+slot*2]=bytes((0x1b,0xe4))
    return b

def rejected(fn):
    try: fn()
    except (ValueError,OSError): return
    raise AssertionError('expected rejection')

checks=0
for src in range(3):
    for dst in range(9):
        with tempfile.TemporaryDirectory() as d:
            d=Path(d); i=d/'in'; i.mkdir(); o=d/'out'; o.mkdir()
            source=make(src,42+src); p=i/'source.srm'; p.write_bytes(source); h=hashlib.sha256(source).hexdigest()
            base=o/'ct_sram.srm'; page=dst//3; k=dst%3; target=base if page==0 else Path(str(base)+f'.page{page+1}')
            other=(k+1)%3; old=make(other,99); target.write_bytes(old)
            backup=Path(str(target)+'.bak'); backup.write_bytes(old)
            f=lambda: import_slot(i,p.name,h,src,o,dst)
            f(); new=target.read_bytes(); assert valid(new,k) and valid(new,other)
            assert new[k*SPAN:(k+1)*SPAN]==source[src*SPAN:(src+1)*SPAN]
            assert new[other*SPAN:(other+1)*SPAN]==old[other*SPAN:(other+1)*SPAN]
            assert p.read_bytes()==source and backup.read_bytes()==old
            assert len(list(o.glob('*.pre-import-*.srm')))==1
            rejected(f); assert target.read_bytes()==new
            checks+=1
with tempfile.TemporaryDirectory() as d:
    d=Path(d); i=d/'in';i.mkdir();o=d/'out';o.mkdir();p=i/'a.srm'; b=make(0,1);p.write_bytes(b);h=hashlib.sha256(b).hexdigest()
    f=lambda name='a.srm', digest=h, dest=0: import_slot(i,name,digest,0,o,dest)
    rejected(lambda:f(digest='bad')); rejected(lambda:f('../a.srm')); (i/'link.srm').symlink_to(p); rejected(lambda:f('link.srm'))
    lock=open(o/'ct_sram.srm.lock','wb');fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB);rejected(f);lock.close()
    assert not (o/'ct_sram.srm').exists(); f(); assert valid((o/'ct_sram.srm').read_bytes(),0)
    b[20]^=1;p.write_bytes(b);rejected(lambda:f(digest=hashlib.sha256(b).hexdigest(),dest=1))
    checks+=5
print(f'{checks} cases passed (27 slot transfers + 5 security/empty battery cases)')

# Occupied slots: no confirmation, stale confirmation, matching confirmation, all 27 combinations.
for src in range(3):
    for dst in range(9):
        with tempfile.TemporaryDirectory() as d:
            d=Path(d); i=d/'in'; i.mkdir(); o=d/'out'; o.mkdir()
            source=make(src,42); p=i/'source.srm'; p.write_bytes(source); h=hashlib.sha256(source).hexdigest()
            base=o/'ct_sram.srm'; page=dst//3; k=dst%3; target=base if page==0 else Path(str(base)+f'.page{page+1}')
            old=bytearray(SIZE)
            for n in range(3):
                part=make(n,90+n)
                old[n*SPAN:(n+1)*SPAN]=part[n*SPAN:(n+1)*SPAN]
                for offset in (0x1ff0,0x1ff8): old[offset+2*n:offset+2*n+2]=part[offset+2*n:offset+2*n+2]
            target.write_bytes(old); digest=hashlib.sha256(old).hexdigest()
            rejected(lambda:import_slot(i,p.name,h,src,o,dst))
            rejected(lambda:import_slot(i,p.name,h,src,o,dst,'0'*64))
            assert target.read_bytes()==old
            import_slot(i,p.name,h,src,o,dst,digest)
            new=target.read_bytes(); assert valid(new,k) and new[k*SPAN:(k+1)*SPAN]==source[src*SPAN:(src+1)*SPAN]
            for n in range(3):
                if n!=k: assert valid(new,n) and new[n*SPAN:(n+1)*SPAN]==old[n*SPAN:(n+1)*SPAN]
            assert p.read_bytes()==source and next(o.glob('*.pre-import-*.srm')).read_bytes()==old
            rejected(lambda:import_slot(i,p.name,h,src,o,dst,digest))
print('27 occupied-destination combinations passed; stale confirmation rejected, original and neighboring slots unchanged')
