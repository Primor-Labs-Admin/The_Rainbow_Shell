import fcntl, hashlib, os, sys, tempfile
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'abalone/project'))
from rsave_bridge import recover_checkpoint
from importar_srm import SIZE, valid
checks=0
def ck(x):
    global checks
    assert x
    checks+=1
def refused(fn):
    try: fn()
    except (OSError,ValueError): ck(True);return
    raise AssertionError('expected refusal')
with tempfile.TemporaryDirectory() as d:
    p=Path(d);base=p/'ct_sram.srm';src=p/'ct_sram.srm.auto.bak';target=p/'ct_sram.recovery.srm'
    good=bytearray(SIZE);good[0x1ff8:0x1ffa]=b'\x1b\xe4';good[0x1ffa:0x1ffc]=b'\x1b\xe4';src.write_bytes(good);base.write_bytes(b'M'*SIZE)
    digest=hashlib.sha256(good).hexdigest();call=lambda:recover_checkpoint(p,'.auto.bak',digest)
    for name in (base,target):
        with open(str(name)+'.lock','wb') as lock:
            fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB);refused(call);ck(not target.exists())
    refused(lambda:recover_checkpoint(p,'.auto.bak','0'*64));ck(not target.exists())
    refused(lambda:recover_checkpoint(p,'/evil',digest));ck(not target.exists())
    target.symlink_to(base);refused(call);ck(target.is_symlink());target.unlink()
    (p/'ct_sram.recovery.srm.bak').write_bytes(good);refused(call);ck(not target.exists());(p/'ct_sram.recovery.srm.bak').unlink()
    call();res=target.read_bytes();ck(valid(res,0));ck(not valid(res,1));ck(not valid(res,2));ck(base.read_bytes()==b'M'*SIZE);ck(src.read_bytes()==good);refused(call);ck(target.read_bytes()==res)
print(f'DEV06 recovery lock/exclusive creation: {checks} checks passed')
