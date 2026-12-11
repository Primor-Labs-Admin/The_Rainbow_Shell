#!/usr/bin/env python3
"""Import one verified Chrono Trigger SRAM slot into a selected The Rainbow Shell save slot.
Runs locally on Linux. Shares the native motor's battery lock. Never opens
or writes ROMs, source saves or existing backup files. Overwrite requires
a SHA-256 of the explicitly confirmed destination page.
"""
import fcntl, hashlib, os, stat, sys, tempfile
from pathlib import Path

SIZE = 8192
SPAN = 0xA00

def checksum(payload):
    a = carry = 0
    for y in range(SPAN-2, -1, -2):
        v = a + int.from_bytes(payload[y:y+2], 'little') + carry
        a, carry = v & 65535, int(v > 65535)
    return a

def word(b, i):
    return int.from_bytes(b[i:i+2], 'little')

def valid(b, slot):
    return len(b)==SIZE and word(b,0x1ff8+2*slot)==0xe41b and word(b,0x1ff0+2*slot)==checksum(b[slot*SPAN:(slot+1)*SPAN])

def empty(b, slot):
    block = b[slot*SPAN:(slot+1)*SPAN]
    return word(b,0x1ff8+2*slot) in (0,65535) and (not any(block) or all(x==255 for x in block))

def safe_dir(p):
    if not p.is_absolute() or p.resolve(strict=True)!=p or not p.is_dir():
        raise ValueError('Pasta ausente ou insegura.')

def read(p, missing=False):
    try:
        fd=os.open(p,os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK|os.O_CLOEXEC)
    except FileNotFoundError:
        if missing: return None
        raise
    with os.fdopen(fd,'rb') as f:
        st=os.fstat(f.fileno())
        if not stat.S_ISREG(st.st_mode) or st.st_size!=SIZE:
            raise ValueError('Arquivo não é SRAM de 8192 bytes.')
        b=f.read(SIZE+1)
        if len(b)!=SIZE: raise ValueError('Tamanho mudou durante a leitura.')
        return b

def import_slot(inbox, name, digest, src, folder, dest, expected=None):
    safe_dir(inbox); safe_dir(folder)
    if Path(name).name!=name or not name.lower().endswith('.srm') or not 0<=src<3 or not 0<=dest<9:
        raise ValueError('Seleção inválida.')
    source=read(inbox/name)
    if hashlib.sha256(source).hexdigest()!=digest or not valid(source,src):
        raise ValueError('A origem mudou ou o slot é inválido.')
    return transfer_slot(source,src,folder,dest,expected)

def transfer_slot(source,src,folder,dest,expected=None):
    safe_dir(folder)
    if not 0<=src<3 or not 0<=dest<9 or not valid(source,src):
        raise ValueError("Slot inválido.")
    base=folder/'ct_sram.srm'; page=dest//3; slot=dest%3
    path=base if page==0 else Path(str(base)+f'.page{page+1}')
    lock=os.open(str(base)+'.lock',os.O_RDWR|os.O_CREAT|os.O_NOFOLLOW|os.O_CLOEXEC,0o600)
    try:
        st=os.fstat(lock)
        if not stat.S_ISREG(st.st_mode) or st.st_uid!=os.geteuid(): raise ValueError('Lock inseguro.')
        try:
            fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        except BlockingIOError as exc:
            raise ValueError("Salvamentos em uso por outra sessão. Feche a outra instância do jogo e confirme novamente; nenhum arquivo foi alterado.") from exc
        previous=read(path,True)
        backup=read(Path(str(path)+'.bak'),True)
        if previous is None and backup is not None: raise ValueError('Recupere a cópia anterior primeiro.')
        old=previous if previous is not None else bytes(SIZE)
        if expected is not None:
            actual = hashlib.sha256(previous).hexdigest() if previous is not None else 'absent'
            if expected != actual: raise ValueError('Destino mudou desde a confirmação; selecione novamente.')
        if not empty(old,slot):
            if not valid(old,slot): raise ValueError('Destino inválido; recupere a partida antes de importar.')
            if expected is None: raise ValueError('Destino ocupado; exige confirmação explícita.')
        if os.path.lexists(str(path)+'.bak') and backup is None: raise ValueError('Backup inseguro.')
        result=bytearray(old)
        result[slot*SPAN:(slot+1)*SPAN]=source[src*SPAN:(src+1)*SPAN]
        for offset in (0x1ff0,0x1ff8):
            result[offset+slot*2:offset+slot*2+2]=source[offset+src*2:offset+src*2+2]
        result[0x1fe0]=slot # Imported slot becomes the last selected conventional save.
        if not valid(result,slot): raise ValueError('Falha na verificação do destino.')
        # Preserve old battery under a unique independent name, not .bak.
        if previous is not None:
            fd,archive=tempfile.mkstemp(prefix=path.name+'.pre-import-',suffix='.srm',dir=folder)
            with os.fdopen(fd,'wb') as f: f.write(previous); f.flush(); os.fsync(f.fileno())
        fd,tmp=tempfile.mkstemp(prefix=path.name+'.import-',dir=folder)
        try:
            with os.fdopen(fd,'wb') as f: f.write(result); f.flush(); os.fsync(f.fileno())
            if read(Path(tmp))!=bytes(result) or read(path,True)!=previous: raise ValueError('Verificação falhou; nada substituído.')
            os.replace(tmp,path)
            dfd=os.open(folder,os.O_RDONLY|os.O_DIRECTORY)
            try: os.fsync(dfd)
            finally: os.close(dfd)
        finally:
            if os.path.exists(tmp): os.unlink(tmp)
    finally:
        os.close(lock)

if __name__=='__main__':
    try:
        if len(sys.argv) not in (7,8): raise ValueError('Argumentos inválidos.')
        import_slot(Path(sys.argv[1]),sys.argv[2],sys.argv[3],int(sys.argv[4]),Path(sys.argv[5]),int(sys.argv[6]),sys.argv[7] if len(sys.argv)==8 else None)
        print('Slot importado. Origem e demais slots preservados.')
    except (OSError,ValueError) as e:
        print('Importação recusada: '+str(e)); sys.exit(1)
