#!/usr/bin/env python3
"""R17: homologação local de candidatos R16; Python 3.10+, sem dependências."""
import argparse, contextlib, hashlib, json, os, pathlib, platform, re, stat, subprocess, sys, tarfile, tempfile, time, zipfile
P=pathlib.Path
COMMIT='63ab5d5253a1c283b874a8a6947780f2e3f1f402'
PACKAGES={
'linux-clean':'151095210635acc103355522e8d3cc8ae1d2788cb241852be0b3599b466b711d',
'windows-clean':'342bc9104550e989288cc95ab6be9b69dd17d9548b8a00b18326cc0ca4000dfa',
'linux-combined':'0e6344e943d813eaa19043bf348a4fdcbefdad0f403420da8a448314f19f2af5',
'windows-combined':'3eb3c3f111c4651b67f9903be2f3708fd1c7de5b88703cb3e4ad1f451fa7b512'}
CASES={
'H01':'Instalação: abrir JOGAR, preparar dados autorizados, fechar e reabrir.',
'H02':'Alternar temas, PT/EN, escalas, reabrir e conferir preferências.',
'H03':'Diálogos, escolhas, transições de épocas e tradução.',
'H04':'Inventário, equipamentos, formação, técnicas e lojas.',
'H05':'Combate clássico/compacto, ataque, técnica, combo, item, alvo e cancelamento.',
'H06':'Minimapa, descoberta, posição, mudança de área e persistência.',
'H07':'Em perfil de teste: salvar Start nos três slots em pontos distintos; datas; cancelar sobrescrita; carregar cada um e conferir progresso; Y nove slots; reabrir e recuperar. Usar somente cópias de saves anteriores, nunca o original.',
'H08':'Teclado, mouse, controle, navegação de modais, foco e reconexão.',
'H09':'Ouvir SPC700, vozes, volumes e transições; fechar normalmente cinco vezes.',
'H10':'Testar 4:3, 16:9, 16:10, 21:9, ambos temas e 100/115/125%.',
'H11':'Sessão prolongada: medir FPS, frametime e RAM com ferramenta local.',
'H12':'Aprovação artística pessoal das duas interfaces e cenas reais.',
'H13':'Instalar, desativar, remover/reimportar módulos; testar versão diferente e fallback.'}
FLAGS=('SCRIPT ERROR','Parse Error','ObjectDB instances leaked','Leaked instance:','ERROR:','VSync','AudioStreamPlaybackWAV')
def require(ok, msg):
    if not ok: raise ValueError(msg)
def digest(p):
    h=hashlib.sha256()
    with p.open('rb') as f:
        for b in iter(lambda:f.read(1024*1024),b''): h.update(b)
    return h.hexdigest()
def safe_name(n):
    p=pathlib.PurePosixPath(n)
    require(p.parts and p.parts[0]=='TheRainbowShell' and not p.is_absolute() and '..' not in p.parts and '\\' not in n and ':' not in n,'Caminho de arquivo inseguro')
    return p

def linked(p):
    return p.is_symlink() or bool(getattr(p.lstat(),'st_file_attributes',0)&0x400)
def guard(p):
    require(all(not linked(q) for q in (p,*p.parents)), 'Link/junção recusado')
def verify(root, exact):
    guard(root)
    guard(root/'SHA256SUMS.txt')
    seen=set()
    for line in (root/'SHA256SUMS.txt').read_text(encoding='utf-8').splitlines():
        h,n=line.split('  ',1); n=n.removeprefix('./'); safe_name('TheRainbowShell/'+n)
        p=root/n
        require(n not in seen and re.fullmatch('[0-9a-f]{64}',h) and p.is_file() and not any(linked(q) for q in [p,*p.parents]) and digest(p)==h,'Manifesto divergente')
        seen.add(n)
    require(COMMIT in (root/'VERSAO.txt').read_text(encoding='utf-8'),'Commit incorreto')
    if exact: require(seen=={p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()}-{'SHA256SUMS.txt'},'Cobertura do manifesto divergente')
    return len(seen)
def prepare(archive, parent):
    h=digest(archive); kind=next((k for k,v in PACKAGES.items() if h==v),None)
    require(kind is not None,'SHA256 não corresponde a candidato R16 aprovado')
    require(parent.is_dir(),'Escolha pasta local existente'); guard(parent)
    session=P(tempfile.mkdtemp(prefix='TRS-R17-',dir=parent)).resolve()
    if os.name!='nt': session.chmod(0o700)
    if kind.startswith('windows'):
        with zipfile.ZipFile(archive) as z:
            for m in z.infolist():
                safe_name(m.filename); require(stat.S_IFMT(m.external_attr>>16)!=stat.S_IFLNK,'Link recusado')
            require(z.testzip() is None,'CRC inválido'); z.extractall(session)
    else:
        with tarfile.open(archive,'r:gz') as z:
            for m in z.getmembers(): safe_name(m.name); require(m.isfile() or m.isdir(),'Link/tipo recusado')
            z.extractall(session, **({'filter':'data'} if hasattr(tarfile,'data_filter') else {}))
    root=session/'TheRainbowShell'; count=verify(root,True)
    for d in ('dados','home','xdg-data','xdg-config','xdg-state','xdg-cache','appdata','localappdata','temp','private'):(session/d).mkdir()
    report={'schema':1,'tool':'R17','candidate_commit':COMMIT,'package_kind':kind,'package_sha256':h,'manifest_files':count,'runs':[],'metrics':[],'manual':{k:'PENDENTE' for k in CASES}}
    write(session,report);return session

def write(session,r):
    # fixed fields only; never include raw logs, paths, hashes of player data, or free text
    p=session/'relatorio.json';tmp=session/'relatorio.tmp'
    with tmp.open('x',encoding='utf-8') as f: json.dump(r,f,ensure_ascii=False,indent=2);f.write('\n')
    os.replace(tmp,p)
def read(session):
    require(session.name.startswith('TRS-R17-') and (session/'dados').is_dir(),'Pasta de sessão inválida')
    guard(session);guard(session/'relatorio.json')
    for name in ('dados','home','xdg-data','xdg-config','xdg-state','xdg-cache','appdata','localappdata','temp','private'):
        q=session/name;require(q.is_dir(),'Diretório isolado ausente');guard(q)
    r=json.loads((session/'relatorio.json').read_text(encoding='utf-8'))
    require(r.get('candidate_commit')==COMMIT and PACKAGES.get(r.get('package_kind'))==r.get('package_sha256'),'Sessão não reconhecida')
    require(set(r)=={'schema','tool','candidate_commit','package_kind','package_sha256','manifest_files','runs','metrics','manual'} and set(r['manual'])==set(CASES) and all(x in ['PASS','FAIL','PENDENTE'] for x in r['manual'].values()),'Estrutura de relatório inválida')
    return r

@contextlib.contextmanager
def exclusive(s):
    guard(s)
    lock=s/'homologacao.lock'
    with lock.open('x',encoding='ascii') as f: f.write('active\n')
    try: yield
    finally: lock.unlink()

def env_for(s):
    env={k:v for k,v in os.environ.items() if not k.startswith(('TRS_','CT_'))}
    # Preserve access to the current display/audio server; profile storage remains isolated.
    if os.name!='nt' and not env.get('XAUTHORITY') and (P.home()/'.Xauthority').is_file(): env['XAUTHORITY']=str(P.home()/'.Xauthority')
    for k,d in {'HOME':'home','USERPROFILE':'home','XDG_DATA_HOME':'xdg-data','XDG_CONFIG_HOME':'xdg-config','XDG_STATE_HOME':'xdg-state','XDG_CACHE_HOME':'xdg-cache','APPDATA':'appdata','LOCALAPPDATA':'localappdata','TMPDIR':'temp','TEMP':'temp','TMP':'temp','TRS_DADOS':'dados'}.items(): env[k]=str(s/d)
    return env

def launch(s,smoke):
    r=read(s);root=s/'TheRainbowShell';kind=r['package_kind'];require(kind.startswith('windows')==(os.name=='nt'),'Pacote incompatível com o sistema local')
    verify(root,False)
    exe=root/('JOGAR.exe' if os.name=='nt' else 'JOGAR')
    env=env_for(s);args=[str(exe)]
    if smoke: args+=['--headless','--audio-driver','Dummy','--quit-after','90'];env['TRS_SEM_DIALOGO']='1'
    idx=len(r['runs'])+1; start=time.monotonic(); raw=s/'private'/f'run-{idx}.log'
    with raw.open('xb') as f: rc=subprocess.run(args,cwd=root,env=env,stdout=f,stderr=subprocess.STDOUT,check=False).returncode
    log=s/('localappdata' if os.name=='nt' else 'xdg-state')/'the-rainbow-shell'/'inicializacao.log'
    # Aggregate known diagnostics only, no raw excerpts or arbitrary names.
    text=raw.read_text(encoding='utf-8',errors='replace')
    if log.is_file(): guard(log);text+='\n'+log.read_text(encoding='utf-8',errors='replace')
    r['runs'].append({'mode':'smoke' if smoke else 'manual_launch','os':platform.system(),'arch':platform.machine(),'exit_code':rc,'duration_seconds':round(time.monotonic()-start,2),'flags':{k:text.count(k) for k in FLAGS}})
    write(s,r);return rc

def main():
    ap=argparse.ArgumentParser(description=__doc__);sub=ap.add_subparsers(dest='cmd',required=True)
    p=sub.add_parser('prepare');p.add_argument('archive',type=P);p.add_argument('--parent',type=P,default=P.cwd())
    p=sub.add_parser('run');p.add_argument('session',type=P);p.add_argument('--smoke',action='store_true')
    p=sub.add_parser('mark');p.add_argument('session',type=P);p.add_argument('case',choices=CASES);p.add_argument('status',choices=['PASS','FAIL','PENDENTE'])
    p=sub.add_parser('metrics');p.add_argument('session',type=P);p.add_argument('--fps',type=float,required=True);p.add_argument('--frametime-ms',type=float,required=True);p.add_argument('--ram-mib',type=float,required=True);p.add_argument('--minutes',type=float,required=True)
    sub.add_parser('checklist');a=ap.parse_args()
    if a.cmd=='prepare': print(prepare(a.archive.resolve(),a.parent.absolute()))
    elif a.cmd in ('run','mark','metrics'):
        s=a.session.absolute()
        with exclusive(s):
            if a.cmd=='run': return launch(s,a.smoke)
            r=read(s)
            if a.cmd=='mark': r['manual'][a.case]=a.status
            else:
                vals=(a.fps,a.frametime_ms,a.ram_mib,a.minutes)
                require(all(0<x<1e7 for x in vals),'Métrica inválida')
                r['metrics'].append(dict(source='manual',fps=a.fps,frametime_ms=a.frametime_ms,ram_mib=a.ram_mib,minutes=a.minutes))
            write(s,r)
    else:
        for k,v in CASES.items(): print(k,v)
    return 0
if __name__=='__main__':
    try: sys.exit(main())
    except (ValueError,OSError,KeyError,zipfile.BadZipFile,tarfile.TarError) as e: print('Operação recusada:',e,file=sys.stderr);sys.exit(2)
