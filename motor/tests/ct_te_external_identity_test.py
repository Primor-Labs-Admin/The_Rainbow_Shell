"""Synthetic voice, indexed PNG, menu and CTAS fixtures; no commercial assets."""
import os, pathlib, struct, subprocess, sys, tempfile, wave, zlib

def png(path, w, h, pixel=1, palette=255):
    def chunk(kind, data):
        return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
    path.parent.mkdir(parents=True,exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,3,0,0,0))+chunk(b'PLTE',bytes([0,0,0,palette,0,0,0,255,0]))+chunk(b'IDAT',zlib.compress((b'\0'+bytes([pixel])*w)*h))+chunk(b'IEND',b''))

def wav(path, value):
    with wave.open(str(path),'wb') as w:
        w.setnchannels(1);w.setsampwidth(2);w.setframerate(8000);w.writeframes(struct.pack('<h',value)*32)

count=0
comparisons=0
base_env={k:v for k,v in os.environ.items() if not k.startswith('CT_')}
def run(args,env=None):
    global count
    p=subprocess.run([sys.argv[1],*map(str,args)],env={**base_env,**(env or {})},check=True,text=True,stdout=subprocess.PIPE)
    result={}
    for line in p.stdout.splitlines():
        if line.startswith('external fixture checks: '): count+=int(line.split()[-1])
        elif len(line.split())==2 and len(line.split()[1])==64: result[line.split()[0]]=line.split()[1]
    return result

def ck(x):
    global comparisons
    assert x
    comparisons+=1

with tempfile.TemporaryDirectory() as tmp:
    root=pathlib.Path(tmp)
    voice={}
    for name in ('base','same','changed','delay','failed','invalid','empty'):
        d=root/name;d.mkdir();wav(d/'a.wav',101 if name=='changed' else 100);wav(d/'b.wav',-200)
        if name=='failed':(d/'a.wav').write_bytes(b'not audio')
        rows=f'crono\tt1\t0\ta.wav\ncrono\tt2\t{1 if name=="delay" else 0}\tb.wav\n'
        if name=='invalid':rows+='invalid\n'
        (d/'map.txt').write_text(rows)
        env={} if name=='empty' else {'CT_VOZ_MAPA':str(d/'map.txt'),'CT_VOZ_RAIZ':str(d)}
        voice[name]=run(['voice',name,d/'a.wav'],env)
    ck(voice['base']==voice['same']);ck(voice['base']['pending']==voice['changed']['pending']);ck(voice['base']['ready']!=voice['changed']['ready']);ck(voice['base']['pending']!=voice['delay']['pending']);ck(voice['base']['ready']!=voice['delay']['ready']);ck(voice['failed']['failed']!=voice['failed']['pending'])
    # A small valid CTAS with one generic entry; new sprite blobs are created by actual overlay.
    raw=b'CTAS'+struct.pack('<II',3,1)+struct.pack('<IIII',9,1,28,1)+b'\x01'
    asset=root/'ct_assets.dat';asset.write_bytes(raw);index=root/'index';index.mkdir();(index/'indice.txt').write_text(f'CTSPR 1 unused {len(raw)} {zlib.crc32(raw):08x}\n')
    sprites={}
    for name in ('base','same','order','pixel'):
        d=root/('sprite-'+name);d.mkdir();(d/'novos.txt').write_text('beta\nalpha\n' if name=='order' else 'alpha\nbeta\n')
        png(d/'novos/alpha.png',8,8,2 if name=='pixel' else 1);png(d/'novos/beta.png',8,8)
        sprites[name]=run(['sprite',asset,d/'novos/alpha.png'],{'CT_SPRITES':'selected','CT_SPRITES_DIR':str(index),'CT_SPRITES_MODS':str(d)})
    ck(sprites['base']==sprites['same']);ck(sprites['base']['registry']!=sprites['order']['registry']);ck(sprites['base']['registry']!=sprites['pixel']['registry']);ck(len({s['neutral'] for s in sprites.values()})==1)
    menus={}
    colors='fundo1 fundo2 painel borda texto fraco ouro usavel sombra barra_pv barra_pm barra_fundo'.split()
    layout='[geral]\nversao=1\npainel_alfa=120\n[cores]\n'+''.join(f'{c}=112233\n' for c in colors)+'[principal]\nopcoes=0,0,30,30\ngrupo=0,0,30,30\nprevia=0,0,30,30\ntempo=0,0,30,30\nrotulos=A|B|C|D|E|F\ngrupo_rotulos=N|P|M\natributos=A|B|C|D|E|F|G\n[itens]\ngrupo=0,0,30,30\nlista=0,0,30,30\ndescricao=0,0,30,30\n'
    for name in ('base','same','layout','font','icon','palette'):
        d=root/('menu-'+name);d.mkdir();(d/'menus.txt').write_text(layout.replace('120','121') if name=='layout' else layout)
        png(d/'fonte.png',128,128,0 if name=='font' else 1);png(d/'icones/opcao0.png',8,8,2 if name=='icon' else 1,200 if name=='palette' else 255)
        menus[name]=run(['menu',d,d/'menus.txt'])
    ck(menus['base']==menus['same']);ck(len({m['neutral'] for m in menus.values()})==1)
    for name in ('layout','font','icon','palette'):ck(menus['base']['menu']!=menus[name]['menu'])
print(f'DEV05.17 external identities: {count+comparisons} checks passed ({count} C + {comparisons} cross-process)')
