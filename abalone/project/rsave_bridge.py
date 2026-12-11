#!/usr/bin/env python3
"""The Rainbow Shell: lossless conventional .rsave v1 import/export. Not save states."""
import hashlib, json, os, stat, sys, tempfile, fcntl
from pathlib import Path
import importar_srm as srm
import save_rainbow_codec as codec

MAX=512*1024
EMPTY_EXT={k:{} for k in ('nomes_longos','textos','limites','extras')}

def sha(data): return hashlib.sha256(data).hexdigest()
def strict_pairs(pairs):
    result={}
    for k,v in pairs:
        if k in result: raise ValueError('Chave JSON duplicada.')
        result[k]=v
    return result

def json_bytes(d):
    return json.dumps(d,ensure_ascii=False,sort_keys=True,separators=(',',':'),allow_nan=False).encode('utf-8')

def read_rsave(folder,name):
    srm.safe_dir(folder)
    if Path(name).name!=name or not name.lower().endswith('.rsave'): raise ValueError('Arquivo fora da pasta autorizada.')
    fd=os.open(folder/name,os.O_RDONLY|os.O_NOFOLLOW|os.O_NONBLOCK|os.O_CLOEXEC)
    with os.fdopen(fd,'rb') as f:
        st=os.fstat(f.fileno())
        if not stat.S_ISREG(st.st_mode) or not 0<st.st_size<=MAX: raise ValueError('Tamanho/formato inválido.')
        raw=f.read(MAX+1)
    if len(raw)!=st.st_size: raise ValueError('Arquivo mudou durante a leitura.')
    doc=json.loads(raw,object_pairs_hook=strict_pairs)
    if not isinstance(doc,dict) or set(doc)-{'formato','versao','jogo','origem','jogo_salvo','rainbow','conferencia'} or doc.get('jogo')!='The Rainbow Shell': raise ValueError('Formato desconhecido.')
    if type(doc.get('versao')) is not int or doc.get('conferencia',{}).get('algoritmo')!='sha256-json-canonico' or codec.validar(doc): raise ValueError('Versão ou selo inválido.')
    if doc.get('rainbow')!=EMPTY_EXT: raise ValueError('Extensões Rainbow não suportadas: importação sem perda indisponível.')
    j=doc['jogo_salvo']; payload=codec.doc_para_slot(j)
    if len(payload)!=srm.SPAN or json_bytes(codec.slot_para_doc(payload))!=json_bytes(j): raise ValueError('Conversão não reversível.')
    origin=doc.get('origem',{})
    if not isinstance(origin,dict) or ('checksum_snes' in origin and origin['checksum_snes']!=srm.checksum(payload)): raise ValueError('Checksum de origem divergente.')
    page=bytearray(srm.SIZE); page[:srm.SPAN]=payload
    page[0x1ff0:0x1ff2]=srm.checksum(payload).to_bytes(2,'little');page[0x1ff8:0x1ffa]=b'\x1b\xe4'
    return raw,bytes(page),j

def inspect(folder,name):
    raw,_,j=read_rsave(folder,name)
    names=[j['personagens'][n]['personagem']+' Nv. '+str(j['personagens'][n]['ficha']['nivel']) for n in j['equipe_ativa'] if n<7]
    r=j['relogio']; t=r['horas_digitos'][::-1]+r['minutos_digitos'][::-1]
    return {'sha':sha(raw),'summary':f"Equipe: {', '.join(names) or 'Não identificada'}\nTempo: {t[0]}{t[1]}:{t[2]}{t[3]} · Ouro: {j['ouro']} G\nLocal (ID): {j['posicao']['local']&0x1ff:03X}"}

def import_rsave(inbox,name,digest,folder,dest,expected):
    raw,page,_=read_rsave(inbox,name)
    if sha(raw)!=digest: raise ValueError('Origem mudou desde a seleção.')
    srm.transfer_slot(page,0,folder,dest,expected)

def export_rsave(folder,n,digest,out):
    srm.safe_dir(folder);srm.safe_dir(out)
    if not 0<=n<9: raise ValueError('Slot inválido.')
    base=folder/'ct_sram.srm';path=base if n<3 else Path(str(base)+f'.page{n//3+1}')
    lock=os.open(str(base)+'.lock',os.O_RDWR|os.O_CREAT|os.O_NOFOLLOW|os.O_CLOEXEC,0o600)
    try:
        st=os.fstat(lock)
        if not stat.S_ISREG(st.st_mode) or st.st_uid!=os.geteuid(): raise ValueError('Lock inseguro.')
        fcntl.flock(lock,fcntl.LOCK_EX|fcntl.LOCK_NB)
        page=srm.read(path);slot=n%3;payload=page[slot*srm.SPAN:(slot+1)*srm.SPAN]
        if not srm.valid(page,slot) or sha(payload)!=digest: raise ValueError('Partida mudou ou está inválida.')
        doc=codec.montar_save(codec.slot_para_doc(payload),{'arquivo':path.name,'sha256_srm':sha(page),'slot':slot+1,'checksum_snes':srm.checksum(payload),'importado_por':'The Rainbow Shell v1'})
        if codec.doc_para_slot(doc['jogo_salvo'])!=payload: raise ValueError('Conversão não reversível.')
        raw=json_bytes(doc);name=f'jogo-{n+1:02d}-{digest}.rsave';target=out/name
        fd,tmp=tempfile.mkstemp(prefix='.rsave-',dir=out)
        try:
            with os.fdopen(fd,'wb') as f: f.write(raw);f.flush();os.fsync(f.fileno())
            # Link is exclusive: never replace an existing export, even if it is a symlink.
            os.link(tmp,target)
            dfd=os.open(out,os.O_RDONLY|os.O_DIRECTORY)
            try: os.fsync(dfd)
            finally: os.close(dfd)
        finally: os.unlink(tmp)
        return name
    finally: os.close(lock)

def recover_checkpoint(folder,suffix,digest):
    """Create a separate recovery battery, never replace it or a manual save."""
    srm.safe_dir(folder)
    if suffix not in ('.auto','.quick','.auto.bak','.quick.bak'): raise ValueError('Checkpoint desconhecido.')
    base=folder/'ct_sram.srm'; target=folder/'ct_sram.recovery.srm'
    locks=[]
    try:
        # Match both native session lock names, in a fixed order.
        for path in (base,target):
            fd=os.open(str(path)+'.lock',os.O_RDWR|os.O_CREAT|os.O_NOFOLLOW|os.O_CLOEXEC,0o600);locks.append(fd)
            st=os.fstat(fd)
            if not stat.S_ISREG(st.st_mode) or st.st_uid!=os.geteuid(): raise ValueError('Lock inseguro.')
            fcntl.flock(fd,fcntl.LOCK_EX|fcntl.LOCK_NB)
        source=srm.read(Path(str(base)+suffix))
        if sha(source)!=digest or not srm.valid(source,0): raise ValueError('Checkpoint mudou ou está inválido.')
        if os.path.lexists(target) or os.path.lexists(str(target)+'.bak'): raise ValueError('Já existe uma recuperação. Arquive-a primeiro.')
        staged=bytearray(source)
        for slot in (1,2):
            staged[slot*srm.SPAN:(slot+1)*srm.SPAN]=bytes(srm.SPAN)
            for offset in (0x1ff0,0x1ff8): staged[offset+slot*2:offset+slot*2+2]=b'\0\0'
        staged[0x1fe0]=0
        if not srm.valid(staged,0) or any(srm.valid(staged,n) for n in (1,2)): raise ValueError('Falha na validação da recuperação.')
        fd,tmp=tempfile.mkstemp(prefix='.recovery-',dir=folder)
        try:
            with os.fdopen(fd,'wb') as f: f.write(staged);f.flush();os.fsync(f.fileno())
            if srm.read(Path(tmp))!=staged: raise ValueError('Falha na verificação do arquivo.')
            os.link(tmp,target) # exclusive, even with another writer
            dfd=os.open(folder,os.O_RDONLY|os.O_DIRECTORY)
            try: os.fsync(dfd)
            finally: os.close(dfd)
        finally: os.unlink(tmp)
    finally:
        for fd in reversed(locks): os.close(fd)

if __name__=='__main__':
    try:
        action,*args=sys.argv[1:]
        if action=='inspect' and len(args)==2: print(json.dumps(inspect(Path(args[0]),args[1]),ensure_ascii=False))
        elif action=='import' and len(args)==6:
            import_rsave(Path(args[0]),args[1],args[2],Path(args[3]),int(args[4]),args[5]);print('Partida Rainbow importada. Origem preservada.')
        elif action=='recover' and len(args)==3:
            recover_checkpoint(Path(args[0]),args[1],args[2]);print('Sessão de recuperação preparada. Use Jogar recuperação e selecione o slot 1.')
        elif action=='export' and len(args)==4: print('Exportado: '+export_rsave(Path(args[0]),int(args[1]),args[2],Path(args[3])))
        else: raise ValueError('Argumentos inválidos.')
    except (OSError,ValueError,TypeError,KeyError,IndexError,AttributeError,OverflowError,RecursionError) as e:
        print('Operação recusada: '+str(e));sys.exit(1)
