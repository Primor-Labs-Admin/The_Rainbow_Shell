#!/usr/bin/env python3
"""Sons de inimigos por síntese pura (numpy), sem ElevenLabs e sem amostra do jogo.
Uso: python3 -I sintetiza_inimigos.py PASTA_SAIDA   -> WAV 16 bit mono 48 kHz + tabela.tsv
Determinístico (semente fixa)."""
import sys, wave, os, numpy as np
SR = 48000
rng = np.random.default_rng(22122026)
def t(d): return np.arange(int(d*SR))/SR
def env(n, a=0.01, r=0.1, curve=1.0):
    e = np.ones(n); na=max(1,int(a*SR)); nr=max(1,int(r*SR))
    e[:na]=np.linspace(0,1,na); e[-nr:]*=np.linspace(1,0,nr)**curve; return e
def lp(x, fc):
    a = np.exp(-2*np.pi*fc/SR); y=np.empty_like(x); s=0.0
    for i,v in enumerate(x): s = a*s+(1-a)*v; y[i]=s
    return y
def bp_noise(n, f, q=6):
    # ressonador de 2 polos aplicado a ruído branco
    w=2*np.pi*f/SR; r=1-w/(2*q); a1=-2*r*np.cos(w); a2=r*r
    x=rng.standard_normal(n); y=np.zeros(n)
    for i in range(2,n): y[i]=x[i]-a1*y[i-1]-a2*y[i-2]
    return y/ (np.abs(y).max()+1e-9)
def saw(f):  # f: array de frequência por amostra
    ph=np.cumsum(f)/SR; return 2*(ph%1)-1
def formant(x, fs, qs=(8,8,8)):
    out=np.zeros_like(x)
    for f,q in zip(fs,qs):
        w=2*np.pi*f/SR; r=1-w/(2*q); a1=-2*r*np.cos(w); a2=r*r; y=np.zeros_like(x)
        for i in range(2,len(x)): y[i]=x[i]-a1*y[i-1]-a2*y[i-2]
        out+=y/(np.abs(y).max()+1e-9)
    return out
def norm(x, peak=0.6):
    return (x/(np.abs(x).max()+1e-9)*peak)
def tanh(x,g=1.5): return np.tanh(g*x)

def growl(f0=90, d=0.6, fs=(500,900,2400), jit=0.08):
    n=int(d*SR); tt=np.arange(n)/SR
    f=f0*(1+0.25*np.sin(2*np.pi*3*tt))*(1-0.3*tt/d)*(1+jit*rng.standard_normal(n).cumsum()/np.sqrt(n)*3)
    x=saw(f)*(0.6+0.4*np.sign(np.sin(2*np.pi*28*tt)))   # rouquidão por modulação de amplitude
    x=formant(x,fs)+0.3*bp_noise(n,1500,2)
    return tanh(norm(x,1),1.4)*env(n,0.03,0.2)
def roar(f0=55, d=1.3): 
    g=growl(f0,d,(350,700,1500),0.12); n=len(g)
    sw=1-0.5*np.abs(np.linspace(-1,1,n))  # cresce e cai
    return tanh(g*sw*2,1.2)*env(n,0.08,0.4)
def screech(f0=2400, d=0.35, n_chirps=1):
    out=np.zeros(int(d*SR*n_chirps*1.1))
    for k in range(n_chirps):
        n=int(d*SR); tt=np.arange(n)/SR
        f0=min(f0,2000)*0.8; f=f0*(1+0.6*tt/d)+200*np.sin(2*np.pi*40*tt); x=np.sin(np.cumsum(f)/SR*2*np.pi)+0.2*np.sin(2*np.cumsum(f)/SR*2*np.pi)
        x*=env(n,0.01,0.12)*(0.7+0.3*np.sin(2*np.pi*35*tt)); o=int(k*d*SR*1.1); out[o:o+n]+=x
    return out
def hiss(d=0.5, fc=5500):
    fc=min(fc,3600); n=int(d*SR); x=bp_noise(n,fc,1.2)+0.5*bp_noise(n,2200,1.5)
    return x*env(n,0.05,0.25)*(0.6+0.4*np.sin(np.linspace(0,np.pi,n)))
def buzz(d=0.6, f=210):
    n=int(d*SR); tt=np.arange(n)/SR
    x=saw(f*(1+0.04*np.sin(2*np.pi*9*tt)))*(0.5+0.5*np.sin(2*np.pi*95*tt)**2)+0.3*bp_noise(n,4000,3)
    return lp(tanh(x,1.2),5000)*env(n,0.03,0.15)
def giggle(d=0.5, f=900, n=5):
    out=np.zeros(int(d*SR)); step=int(d*SR/n)
    for k in range(n):
        m=int(step*0.7); tt=np.arange(m)/SR
        fr=f*(1.25 if k%2 else 1.0)*(1-0.15*tt/(m/SR)); x=formant(saw(np.full(m,0)+fr),(900,1800,3000))*env(m,0.005,0.04)
        out[k*step:k*step+m]+=norm(x,1)*(1-k/(n*1.4))
    return out
def moan(d=0.9, f0=140):
    n=int(d*SR); tt=np.arange(n)/SR; f=f0*(1+0.15*np.sin(2*np.pi*4.5*tt))*(1-0.35*tt/d)
    x=formant(saw(f),(400,800,2200),(5,5,5))+0.5*bp_noise(n,2500,1.5)*0.4
    return norm(x,1)*env(n,0.15,0.4)
def rustle(d=0.5):
    n=int(d*SR); x=bp_noise(n,3500,0.9)*(rng.random(n)>0.7)+0.4*bp_noise(n,1800,1.2)
    return lp(x,6000)*env(n,0.02,0.25)*(0.5+0.5*np.abs(np.sin(np.linspace(0,9,n))))
def rumble(d=0.8, f=45):
    n=int(d*SR); tt=np.arange(n)/SR
    x=saw(f*(1+0.05*rng.standard_normal(n).cumsum()/np.sqrt(n)*4))+0.6*lp(rng.standard_normal(n),180)*4
    x=lp(x,320)
    x+=0.25*lp(rng.standard_normal(n),900)*(rng.random(n)>0.9993).cumsum()%2*0  # sem estalos de banda larga
    x+=0.35*lp(bp_noise(n,500,2),700)*(0.5+0.5*np.sin(2*np.pi*7*tt))
    return norm(x,1)*env(n,0.03,0.4)
def grunt(d=0.3, f0=140, fs=(600,1100,2600)):
    n=int(d*SR); tt=np.arange(n)/SR; f=f0*(1-0.35*tt/d)
    x=formant(saw(f),fs)+0.2*bp_noise(n,2000,2); return norm(x,1)*env(n,0.01,0.15)
def pain(d=0.35, f0=420):
    n=int(d*SR); tt=np.arange(n)/SR; f=f0*(1+0.5*tt/d)*(1-0.7*(tt/d)**3)
    x=formant(saw(f),(700,1500,2800))*(0.8+0.2*np.sin(2*np.pi*30*tt)); return norm(x,1)*env(n,0.01,0.12)
def bleep(f1=900,f2=1500,d=0.25,steps=3):
    # blips de seno com um harmônico leve e ataque de 8 ms (a versão de 22/12 usava onda quadrada: ardida)
    out=[]
    for k in range(steps):
        n=int(d/steps*SR); f=np.linspace(f1,f2,steps)[k]; tt=np.arange(n)/SR
        e=env(n,0.008,0.04)*np.exp(-tt*9)
        out.append((np.sin(2*np.pi*f*tt)+0.18*np.sin(2*np.pi*f*2*tt))*e*0.5)
    return np.concatenate(out)
def tink(d=0.3,f=720):
    # pancada metálica curta e abafada (dor de máquina): dois parciais que decaem rápido + um zumbido que cai
    n=int(d*SR); tt=np.arange(n)/SR
    x=np.sin(2*np.pi*f*tt)*np.exp(-tt*26)+0.45*np.sin(2*np.pi*f*2.76*tt)*np.exp(-tt*38)
    x+=0.35*np.sin(np.cumsum(f*0.8*np.exp(-tt*5))/SR*2*np.pi)*np.exp(-tt*9)
    return x*env(n,0.004,0.06)
def servo(d=0.3,f0=160,f1=260):
    n=int(d*SR); f=np.linspace(f0,f1,n)
    return lp(saw(f),1400)*env(n,0.03,0.1)
def robot_voice(d=0.7, f0=110, ring=60):
    n=int(d*SR); tt=np.arange(n)/SR; x=saw(np.full(n,f0)*(1+0.05*np.sin(2*np.pi*3*tt)))
    x=formant(x,(500,1400,2500),(10,10,10))*(0.65+0.35*np.sin(2*np.pi*ring*tt))
    return lp(tanh(norm(x,1),1.2),3200)*env(n,0.03,0.15)
def fire(d=0.9):
    n=int(d*SR); x=lp(bp_noise(n,900,0.7)*3,2500)+0.4*bp_noise(n,300,1)
    return norm(x,1)*env(n,0.08,0.4)*(0.6+0.4*np.abs(np.sin(np.linspace(0,14,n))))

R=[]  # (arquivo, descrição, uso, sinal)
def add(nome, desc, uso, x): R.append((nome,desc,uso,x))
# famílias comuns (investida, golpe forte, dor)
fam = {
 'aves':      [('investida',screech(2600,0.3,2)),('golpe',screech(1800,0.45,1)),('dor',screech(3200,0.25,1))],
 'feras':     [('investida',growl(110,0.45)),('golpe',growl(75,0.7,(450,800,2200))),('dor',pain(0.35,380))],
 'dinossauros':[('investida',roar(70,0.9)),('golpe',roar(48,1.4)),('dor',growl(60,0.5,(300,600,1400)))],
 'insetos':   [('investida',buzz(0.5,230)),('golpe',buzz(0.7,160)),('dor',screech(3800,0.2,2))],
 'diabretes': [('investida',giggle(0.5,1000,5)),('golpe',giggle(0.6,700,3)),('dor',pain(0.3,900))],
 'repteis':   [('investida',hiss(0.5,5500)),('golpe',hiss(0.8,4000)),('dor',pain(0.3,500)*0.8)],
 'mortos':    [('investida',moan(0.8,130)),('golpe',moan(1.2,95)),('dor',moan(0.6,180))],
 'plantas':   [('investida',rustle(0.5)),('golpe',rustle(0.8)),('dor',pain(0.3,260)*0.6)],
 'pedra':     [('investida',rumble(0.7,45)),('golpe',rumble(1.0,34)),('dor',rumble(0.4,70))],
 'humanoides':[('investida',grunt(0.3,150)),('golpe',grunt(0.45,110)),('dor',pain(0.35,300))],
 'bestas':    [('investida',roar(65,0.9)),('golpe',roar(52,1.2)),('dor',growl(80,0.45))],
 'robos':     [('investida',servo(0.35,170,300)),('golpe',bleep(420,900,0.4,3)),('dor',tink(0.3,700))],
}
desc={'investida':'investida/ataque','golpe':'golpe forte','dor':'dor/morte'}
for f,l in fam.items():
    for k,x in l: add(f'familia_{f}_{k}', f'{f}: {desc[k]}', 'família', x)
# chefes e voz-efeito
add('chefe_heckran_rugido','Heckran: rugido de ataque','chefe',roar(60,1.0)); add('chefe_heckran_dor','Heckran: dor','chefe',growl(70,0.5))
add('chefe_nizbel_rugido','Nizbel: rugido elétrico','chefe',tanh(roar(75,1.0)+0.4*buzz(1.0,120)[:int(1.0*SR)] if False else roar(75,1.0),1.2))
add('chefe_nizbel_dor','Nizbel: dor','chefe',growl(85,0.5))
add('chefe_rust_tyrant_rugido','Rust Tyrant: rugido','chefe',roar(50,1.4)); add('chefe_rust_tyrant_dor','Rust Tyrant: dor','chefe',growl(55,0.55))
add('chefe_giga_gaia_rugido','Giga Gaia: retumbar','chefe',rumble(1.3,38)); add('chefe_giga_gaia_dor','Giga Gaia: dor','chefe',rumble(0.5,60))
add('chefe_zombor_rugido','Zombor: gemido','chefe',moan(1.4,80)); add('chefe_zombor_dor','Zombor: dor','chefe',moan(0.7,120))
add('chefe_dragon_tank_rugido','Dragon Tank: rugido mecânico','chefe',tanh(roar(60,1.0)*robot_voice(1.0,60,40)[:int(1.0*SR)]*3,1.1)); add('chefe_dragon_tank_dor','Dragon Tank: dor','chefe',tink(0.4,420))
add('chefe_black_tyrano_rugido','Black Tyrano: rugido','chefe',roar(45,1.6)); add('chefe_black_tyrano_dor','Black Tyrano: dor','chefe',growl(60,0.6))
add('chefe_yakra_investida','Yakra: grito de investida','chefe',roar(95,0.8)); add('chefe_yakra_riso','Yakra: risada grave','chefe',giggle(0.8,300,6))
add('chefe_mud_imp_rugido','Mud Imp: guincho','chefe',giggle(0.6,600,4)); add('chefe_mud_imp_dor','Mud Imp: dor','chefe',pain(0.4,700))
add('voz_son_of_sun_sopro','Son of Sun: sopro de fogo','voz-efeito',fire(1.0)); add('voz_son_of_sun_dor','Son of Sun: dor','voz-efeito',moan(0.6,300))
add('voz_golem_retumbar','Golem: retumbar','voz-efeito',rumble(1.2,40)); add('voz_golem_dor','Golem: dor','voz-efeito',rumble(0.5,55))
add('voz_mae_cerebro_alerta','Mãe Cérebro: voz sintética (sem palavra)','voz-efeito',robot_voice(0.9,100,70)); add('voz_mae_cerebro_dor','Mãe Cérebro: falha','voz-efeito',tink(0.45,900))
add('voz_robo_r_alerta','Robôs R: bipes de alvo','voz-efeito',bleep(700,1700,0.4,4)); add('voz_robo_r_dor','Robôs R: pane','voz-efeito',tink(0.35,640))
add('voz_gato_cantiga','Gato: cantiga de robô (sem palavra)','voz-efeito',robot_voice(0.8,220,35)); add('voz_gato_dor','Gato: pane','voz-efeito',tink(0.3,820))

CORTE={'aves':3200,'insetos':3200,'repteis':3600,'robos':3400,'dr':3800,'mae_cerebro':3600,'robo_r':3400,'gato':3600}
def corte_de(nome):
    for k,v in CORTE.items():
        if k in nome: return v
    return 5200
def suave(x,fc,rms_alvo=0.085,pico_max=0.5):
    # filtro de agudos em FFT (queda suave a partir de fc), tira DC, iguala o volume por RMS e limita o pico
    x=x-np.mean(x); X=np.fft.rfft(x); f=np.fft.rfftfreq(len(x),1/SR); X*=1/(1+(f/fc)**4)
    x=np.fft.irfft(X,len(x)); r=np.sqrt((x**2).mean())+1e-9; x*=rms_alvo/r
    pk=np.abs(x).max()
    if pk>pico_max: x=pico_max*np.tanh(x/pico_max)
    return x
os.makedirs(sys.argv[1],exist_ok=True)
with open(os.path.join(sys.argv[1],'tabela.tsv'),'w') as tb:
    tb.write('arquivo\tdescricao\tgrupo\tduracao_s\tpico\n')
    for nome,d,uso,x in R:
        x=suave(np.asarray(x,float),corte_de(nome))
        # fade final de 5 ms para evitar clique
        k=int(0.005*SR); x[-k:]*=np.linspace(1,0,k)
        p=os.path.join(sys.argv[1],nome+'.wav')
        with wave.open(p,'wb') as w:
            w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes())
        tb.write(f'{nome}.wav\t{d}\t{uso}\t{len(x)/SR:.2f}\t{np.abs(x).max():.2f}\n')
print(len(R),'sons')
