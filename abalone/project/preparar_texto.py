#!/usr/bin/env python3
"""Trusted local TRSTEXT/1 -> CTMD adapter. No ROM access or executable mod content.
The overlay is derived only on the user's computer from its verified CTAS.
"""
import hashlib,json,os,re,struct,sys,tempfile
from pathlib import Path
def require(ok,why):
    if not ok: raise ValueError(why)
def digest(b): return hashlib.sha256(b).hexdigest()
def read_regular(p,limit):
    require(not p.is_symlink() and p.is_file() and p.stat().st_size<=limit,"arquivo local inválido")
    return p.read_bytes()
def integer(s,maxval):
    require(isinstance(s,str) and re.fullmatch(r"0|[1-9][0-9]{0,9}",s)!=None,"índice inválido")
    i=int(s); require(i<=maxval,"índice excede limite"); return i
def read_ctas(raw):
    require(len(raw)>=12 and raw[:8]==b"CTAS"+struct.pack("<I",3),"base CTAS inválida")
    n=struct.unpack_from("<I",raw,8)[0]; top=12+16*n
    require(0<n<=100000 and top<=len(raw),"diretório CTAS inválido")
    result={};spans=[]
    for i in range(n):
        t,k,o,l=struct.unpack_from("<4I",raw,12+16*i)
        require((t,k) not in result and top<=o<=o+l<=len(raw),"entrada CTAS inválida")
        result[t,k]=raw[o:o+l]
        if l: spans.append((o,o+l))
    spans.sort()
    require(all(x[1]<=y[0] for x,y in zip(spans,spans[1:])),"sobreposição CTAS")
    return result
def strings(blob):
    require(len(blob)>=2,"lista ausente")
    n=struct.unpack_from("<H",blob)[0]; p=2; out=[]
    for i in range(n):
        require(p+2<=len(blob),"lista truncada")
        l=struct.unpack_from("<H",blob,p)[0];p+=2
        require(p+l<=len(blob),"texto truncado")
        out.append(blob[p:p+l]);p+=l
    require(p==len(blob),"lista excedente")
    return out
def pack(rows):
    return struct.pack("<H",len(rows))+b"".join(struct.pack("<H",len(s))+s for s in rows)
def translated(s):
    require(isinstance(s,str) and "\0" not in s,"texto inválido")
    b=s.encode("utf-8")
    require(len(b)<4096,"texto longo demais")
    return b
def patch_list(base,changes,limit):
    require(isinstance(changes,dict) and len(changes)<=limit,"lista de tradução inválida")
    rows=strings(base)
    for i,s in changes.items():
        k=integer(i,len(rows)-1); rows[k]=translated(s)
    return pack(rows)
BASE_KEYS={"formato","base_sha256","dialogos","fonte","locais"}
def merge_amplo(dlg,extra):
    # Variante da interface Abalone: só troca textos que já existem em `dialogos` (mesmo banco, mesmo índice).
    require(isinstance(extra,dict) and set(extra)<=set(dlg),"diálogos amplos inválidos")
    out={k:dict(v) for k,v in dlg.items()}
    for k,rows in extra.items():
        require(isinstance(rows,dict) and set(rows)<=set(out[k]),"diálogos amplos inválidos")
        out[k].update(rows)
    return out
def compose(entries,profile,base_hash,amplo=False):
    require(isinstance(profile,dict) and BASE_KEYS<=set(profile)<=BASE_KEYS|{"dialogos_amplo"} and profile["formato"]=="trs-text/1" and profile["base_sha256"]==base_hash,"perfil ou versão incompatível")
    new={}
    dlg=profile["dialogos"]; require(isinstance(dlg,dict) and 0<len(dlg)<=128,"tabelas de diálogo inválidas")
    if "dialogos_amplo" in profile: merged=merge_amplo(dlg,profile["dialogos_amplo"])
    if amplo and "dialogos_amplo" in profile: dlg=merged
    total=0
    for k,rows in dlg.items():
        idx=integer(k,0x3fffff); key=(9,idx)
        require(key in entries,"tabela de diálogo não existe na base")
        new[key]=patch_list(entries[key],rows,256);total+=len(rows)
    require(0<total<=16384,"quantidade de diálogos inválida")
    font=bytearray(entries[14,0]);require(len(font)==95*49,"fonte incompatível")
    edits=profile["fonte"];require(isinstance(edits,list) and 0<len(edits)<=1024,"alterações de glifos inválidas")
    prev=0
    for item in edits:
        require(isinstance(item,list) and len(item)==2 and type(item[0])==int and isinstance(item[1],str) and re.fullmatch(r"(?:[0-9a-f]{2})+",item[1]),"trecho de fonte inválido")
        pos,h=item; data=bytes.fromhex(h);end=pos+len(data)
        require(pos>=prev and ((84<=pos<end<=95) or (95+84*48<=pos<end<=95*49)),"trecho fora dos glifos extras")
        font[pos:end]=data;prev=end
    require(all(0<x<=12 for x in font[84:95]),"largura de glifo inválida")
    new[14,0]=bytes(font)
    loc=profile["locais"];require(isinstance(loc,dict) and len(loc)<=112,"locais inválidos")
    new[8,3]=patch_list(entries[8,3],loc,112)
    world={str(int(k)-106):v for k,v in loc.items() if integer(k,111)>=106}
    new[8,2]=patch_list(entries[8,2],world,6)
    return {k:v for k,v in new.items() if v!=entries[k]}
def make_diff(entries,new):
    require(new and len(new)<=256,"sem tradução aplicável")
    out=bytearray(b"CTMD"+struct.pack("<II",1,len(new)))
    for (t,i),v in sorted(new.items()):
        old=entries[t,i]
        require(v and len(v)<16*1024*1024,"entrada de tradução inválida")
        out+=struct.pack("<III",t,i,len(old))+hashlib.sha256(old).digest()+struct.pack("<IIII",len(v),1,0,len(v))+v
    return bytes(out)
def atomic(path,data):
    require(not path.is_symlink() and (not path.exists() or path.is_file()),"destino inseguro")
    fd,tmp=tempfile.mkstemp(prefix=".texto-",dir=path.parent)
    try:
        with os.fdopen(fd,"wb") as f: f.write(data)
        os.replace(tmp,path)
    finally:
        if os.path.exists(tmp): os.unlink(tmp)
def main():
    require(len(sys.argv) in (4,5) and (len(sys.argv)==4 or sys.argv[4]=="amplo"),"uso: preparar_texto.py BASE RAIZ ID=OPCAO [amplo]")
    amplo=len(sys.argv)==5
    base,root=map(Path,sys.argv[1:3]); selection=sys.argv[3]
    require(re.fullmatch(r"[a-z0-9_]{1,40}=[A-Za-z0-9_-]{1,64}",selection)!=None,"seleção inválida")
    require(base.is_absolute() and root.is_absolute() and not base.is_symlink() and not root.is_symlink(),"pasta inválida")
    mid,oid=selection.split("="); directory=root/mid
    require(not directory.is_symlink(),"pasta de mod insegura")
    mf=read_regular(directory/"mod.json",8*1024*1024);m=json.loads(mf)
    require(m["id"]==mid and len(m["options"])==2,"manifesto inválido")
    opt=m["options"][1]
    require(opt["id"]==oid and opt["patches"]==[] and "texto_nativo" in opt,"opção inválida")
    raw=read_regular(base/"ct_assets.dat",512*1024*1024); h=digest(raw)
    expected=json.loads(read_regular(Path(__file__).resolve().parent/"primeira_execucao_esperado.json",65536))
    require(h==expected["ct_assets.dat"]["sha256"],"base original não corresponde à versão")
    entries=read_ctas(raw);new=compose(entries,opt["texto_nativo"],h,amplo)
    diff=make_diff(entries,new)
    folder=base/"mods";require(not folder.is_symlink(),"pasta de montagem insegura")
    folder.mkdir(exist_ok=True)
    dst=folder/(selection+".ctmd")
    atomic(dst,diff)
    meta={"formato":"trsctmd/1","gerador":"ctmodmotor-r02c-1","selecao":selection,"manifestos":{mid:digest(mf)},"base_sha256":h,"ctmd_sha256":digest(diff)}
    atomic(Path(str(dst)+".json"),(json.dumps(meta,sort_keys=True)+"\n").encode())
    print("Tradução preparada localmente:",len(new),"entradas nativas. ROM intacta.")
if __name__=="__main__":
    try: main()
    except (ValueError,KeyError,TypeError,OSError,struct.error,IndexError) as e:
        print("Preparação de idioma recusada:",str(e)[:200],file=sys.stderr);sys.exit(1)
