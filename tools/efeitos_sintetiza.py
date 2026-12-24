#!/usr/bin/env python3
"""Sintetizador v2 (suave): mede o som original (altura, espectro, envelope, volume) e gera uma versão limpa.
Só números medidos entram na síntese; nenhuma amostra do original é copiada. Saída: 32.040 Hz estéreo.
Diferenças da v1: volume igual ao do original (a v1 normalizava tudo a 0,85), espectro suavizado (sem os
espinhos do chip), harmônicos só onde há altura clara, curva de timbre que tira o "ardido" de 3 a 8 kHz."""
import numpy as np, wave, os, sys
SKIP=set()   # depuração: 'h' sem harmônicos, 'n' sem ruído, 'r' sem normalização final
from scipy.signal import stft, istft, butter, sosfilt, fftconvolve
SR=32040
N=1024; H=128
# curva de timbre (dB) por frequência: tira aspereza sem escurecer o som
EQ_F=np.array([0,1200,2500,4000,5500,7000,9000,12000,16020.])
EQ_DB=np.array([0,0,-1.0,-3.0,-5.0,-8.0,-14.0,-24.0,-40.0])
FORCA=[1.0]
def eq(f): return 10**(FORCA[0]*np.interp(f,EQ_F,EQ_DB)/20)
def ler(p):
    w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels()).astype(float)/32768
    return x.mean(1), w.getframerate()
def gravar(p,y):
    a=np.round(np.clip(y,-1,1)*32767).astype('<i2')
    w=wave.open(p,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(a.tobytes()); w.close()
def rms_st(x,win):
    k=np.ones(win)/win; return np.sqrt(np.maximum(fftconvolve(x**2,k,'same'),1e-14))
def f0_track(x,n_fr):
    """altura por quadro (autocorrelação normalizada); devolve f0 e confiança"""
    NF=2048; w=np.hanning(NF); L=len(x); f0=np.zeros(n_fr); cf=np.zeros(n_fr)
    lo=int(SR/2400); hi=int(SR/35)
    for i in range(n_fr):
        c=i*H; seg=x[max(0,c-NF//2):c+NF//2]
        if len(seg)<NF: seg=np.pad(seg,(0,NF-len(seg)))
        seg=seg*w
        if (seg**2).sum()<1e-7: continue
        F=np.fft.rfft(seg,2*NF); r=np.fft.irfft(F*np.conj(F))[:NF]; r=r/(r[0]+1e-12)
        seg_r=r[lo:hi]
        if len(seg_r)<3: continue
        # primeiro pico forte (evita erro de oitava para baixo)
        m=seg_r.max(); idx=np.where((seg_r[1:-1]>=seg_r[:-2])&(seg_r[1:-1]>=seg_r[2:])&(seg_r[1:-1]>0.85*m))[0]
        if len(idx)==0: continue
        k=idx[0]+1+lo
        # refino parabólico
        a,b,cc=r[k-1],r[k],r[k+1]; d=(a-cc)/(2*(a-2*b+cc)+1e-12); lag=k+np.clip(d,-1,1)
        f0[i]=SR/lag; cf[i]=r[k]
    return f0,cf
def med3(v,k=5):
    p=np.pad(v,(k//2,k//2),'edge'); return np.median(np.stack([p[i:i+len(v)] for i in range(k)]),0)
def sintetizar(x,sr_in=32040,seed=1,largura=1.0):
    assert sr_in==SR
    x=x[:int(6*SR)]; L=len(x)
    if L<64: return np.zeros((256,2))
    pk_o=np.abs(x).max()
    f0p,cfp=f0_track(x,max(1,L//H)); vf=f0p[cfp>0.55]; W=0.012 if len(vf)<3 else max(0.012,min(0.04,2.2/max(np.median(vf),40)))
    wn=int(W*SR)
    e=rms_st(x,wn)                                  # envelope do original (volume real)
    f,t,Z=stft(x,SR,nperseg=N,noverlap=N-H,boundary='zeros',padded=True)
    M=np.abs(Z); nfr=M.shape[1]
    # espectro suavizado (potência) em frequência e um pouco no tempo
    P=M**2
    ker=np.exp(-0.5*(np.arange(-6,7)/2.2)**2); ker/=ker.sum()
    Ps=np.stack([np.convolve(P[:,i],ker,'same') for i in range(nfr)],1)
    kt=np.array([.25,.5,.25]); Ps=np.stack([np.convolve(np.pad(Ps[b],(1,1),'edge'),kt,'valid') for b in range(Ps.shape[0])],0)
    S=np.sqrt(Ps+1e-14)
    # força da curva: sons brilhantes por natureza perdem menos, para continuarem parecidos com o original
    cen0=(f*S.sum(1)).sum()/S.sum(); FORCA[0]=1.0
    for fs in (1.0,0.8,0.6,0.45,0.3):
        FORCA[0]=fs; c1=(f*(S*eq(f)[:,None]).sum(1)).sum()/(S*eq(f)[:,None]).sum()
        if c1>=0.72*cen0: break
    # altura e tonalidade
    f0,cf=f0_track(x,nfr)
    f0=np.where(cf>0.55,f0,0)
    ref=0
    for i in range(nfr):             # salto para um harmônico (2x, 3x...) volta para a fundamental
        if f0[i]>0:
            if ref>0:
                n=round(f0[i]/ref)
                if n>=2 and abs(f0[i]/ref-n)<0.06*n: f0[i]=f0[i]/n
            ref=f0[i]
    f0=med3(f0,5)
    wt=np.clip((cf-0.55)/0.3,0,0.92)*(f0>0); wt=np.convolve(wt,[.25,.5,.25],'same')
    tt_s=np.arange(L)/SR; tt_f=np.arange(nfr)*H/SR
    # -------- ruído: magnitude suave × fase aleatória × curva de timbre
    G=eq(f)[:,None]
    rng=np.random.default_rng(seed)
    out_n=[]; phc=rng.random(S.shape)
    for ch in range(2):
        ph=np.exp(2j*np.pi*(phc if ch==0 else (0.6*phc+0.8*rng.random(S.shape)) ))
        ph=np.exp(1j*np.angle(0.7*np.exp(2j*np.pi*phc)+0.714*np.exp(2j*np.pi*rng.random(S.shape)))) if ch==1 else np.exp(2j*np.pi*phc)
        _,yn=istft(S*G*ph,SR,nperseg=N,noverlap=N-H,boundary=True)
        yn=yn[:L] if len(yn)>=L else np.pad(yn,(0,L-len(yn)))
        out_n.append(yn)
    # -------- harmônicos: amplitudes lidas do espectro bruto nos múltiplos de f0
    Hh=[np.zeros(L),np.zeros(L)]
    if (wt>0.05).any():
        # f0 contínuo: segura o último valor onde não há altura
        fh=f0.copy(); last=0
        for i in range(nfr):
            if fh[i]>0: last=fh[i]
            elif last>0: fh[i]=last
        for i in range(nfr-1,-1,-1):
            if fh[i]==0: fh[i]=fh[i+1] if i+1<nfr and fh[i+1]>0 else 0
        Fs=np.interp(tt_s,tt_f,fh); Ws=np.interp(tt_s,tt_f,wt)
        kmax=int(min(60,9000/max(fh[fh>0].min(),75)))
        binw=f[1]-f[0]
        for ch,det in enumerate((-1.5,1.5)):
            acc=np.zeros(L)
            for k in range(1,kmax+1):
                fk=k*fh; ok=(fk<9500)&(fh>0)&(wt>0.05)
                if not ok.any(): break
                # amplitude do pico bruto (±15% de f0, ao menos 1 bin)
                a=np.zeros(nfr)
                for i in np.where(ok)[0]:
                    c=fk[i]/binw; wdt=max(1,0.15*fh[i]/binw); lo=int(max(0,np.floor(c-wdt))); hi=int(min(len(f)-1,np.ceil(c+wdt)))
                    a[i]=M[lo:hi+1,i].max()*0.5+S[int(min(len(f)-1,round(c))),i]*0.5   # meio pico, meio envelope: suaviza
                a*=eq(np.minimum(fk,16000))
                a=np.convolve(a*np.minimum(1,wt/0.3),[1/16,4/16,6/16,4/16,1/16],'same')
                A=np.interp(tt_s,tt_f,a)
                if k==1:
                    ph1=2*np.pi*np.cumsum(Fs*(1+det/1200*np.log(2)))/SR
                acc+=A*np.sin(k*ph1)
            Hh[ch]=acc
    # -------- mistura com o mesmo volume do original em cada instante
    outs=[]
    Ws_=np.interp(tt_s,tt_f,wt)
    for ch in range(2):
        hn=Hh[ch]; nn=out_n[ch]
        sm=lambda g:np.convolve(g,np.ones(int(0.006*SR))/int(0.006*SR),'same')
        hn=hn*sm(np.clip(e*np.sqrt(Ws_)/rms_st(hn,wn),0,6)) if np.abs(hn).max()>0 else hn
        nn=nn*sm(np.clip(e*np.sqrt(1-Ws_*0.97)/rms_st(nn,wn),0,np.maximum(0.35,3*rms_st(nn,4*wn)/rms_st(nn,wn)*0+3)))
        outs.append((0 if 'h' in SKIP else hn)+(0 if 'n' in SKIP else nn))
    y=np.stack(outs,1)
    cen=(f*S.sum(1)).sum()/S.sum()
    # grave sozinho some em alto-falante pequeno: harmônicos suaves
    if cen<350:
        sos=butter(2,[150/(SR/2),1500/(SR/2)],'band',output='sos')
        low=sosfilt(butter(2,300/(SR/2),'low',output='sos'),y,axis=0)
        ex=sosfilt(sos,np.tanh(2.2*low/ (np.abs(low).max()+1e-9)),axis=0)
        ex*= (np.sqrt((low**2).mean())+1e-9)/(np.sqrt((ex**2).mean())+1e-9)*0.45
        y=y+ex
    # sala bem leve só em sons longos
    if L/SR>0.45:
        Li=int(0.12*SR); ir=rng.standard_normal((2,Li))*np.exp(-np.arange(Li)/(0.03*SR)); ir[:,0]=0
        sosl=butter(1,3500/(SR/2),'low',output='sos'); ir=sosfilt(sosl,ir,axis=1); ir/=np.sqrt((ir**2).sum(1,keepdims=True))
        y=np.stack([y[:,c]+0.07*fftconvolve(y[:,c],ir[c])[:L] for c in range(2)],1)
    # volume final = o do original instante a instante (suave)
    m=y.mean(1); r=e/rms_st(m,max(wn,int(0.02*SR))); r=np.clip(r,0.2,5); r=np.convolve(r,np.ones(int(0.01*SR))/int(0.01*SR),'same')
    y=y*(1 if 'r' in SKIP else r[:,None])
    y=sosfilt(butter(2,9500/(SR/2),'low',output='sos'),y,axis=0)
    # ataque e fim limpos
    a=max(2,int(0.0015*SR)); y[:a]*=np.linspace(0,1,a)[:,None]; rr=min(L//2,int(0.015*SR)); y[-rr:]*=np.linspace(1,0,rr)[:,None]
    # teto de pico: não passa de 1,35× o pico do original (mín. 0,3, máx. 0,7); reduz o conjunto, sem distorcer
    teto=min(0.75,max(0.3,1.8*pk_o)); pk=np.abs(y).max()
    if pk>teto*0.8: y=teto*np.tanh(y/teto)
    return y

# ---------------------------------------------------------------------------------------------------------------
# Modo lote: tools/efeitos_sintetiza.py ORIGINAIS ATUAIS SAIDA [id ...]
#   ORIGINAIS = pasta com campo_NN.wav / batalha_NN.wav extraídos da SUA ROM (CT_EFEITOS_EXTRAI), nunca no repositório
#   ATUAIS    = pasta audio/ do módulo golpes_novos (dá o comprimento de cada arquivo e quais são laços de 0,5 s)
#   SAIDA     = pasta onde gravar os WAV novos (32.040 Hz estéreo, 16 bits)
# Mantém o comprimento do arquivo atual (o teto de 64 MiB de PCM do motor já está quase cheio).
def periodo_laco(x):
    """Ciclo (s) de um efeito que repete, medido no original: autocorrelação do espectro por bandas, sem o ataque.
    Devolve None se não há ciclo claro (aí o laço fica em 0,5 s)."""
    from scipy.signal import stft as _stft
    x=x[int(1*SR):]
    if len(x)<SR*3: return None
    f,t,Z=_stft(x,SR,nperseg=512,noverlap=384,boundary=None,padded=True); P=np.abs(Z)**2
    ed=[0,150,300,500,800,1200,1800,2600,3500,4500,5500,6500,8000,10000,13000,16020]
    B=np.stack([P[(f>=ed[i])&(f<ed[i+1])].sum(0) for i in range(len(ed)-1)]); F=np.log(B+1e-9); F-=F.mean(1,keepdims=True)
    hop=t[1]-t[0]; n=F.shape[1]
    ac=np.array([(F[:,:n-l]*F[:,l:]).sum()/np.sqrt((F[:,:n-l]**2).sum()*(F[:,l:]**2).sum()+1e-9) for l in range(1,int(5/hop))])
    lags=np.arange(1,len(ac)+1)*hop
    for i in range(1,len(ac)-1):
        if lags[i]>0.12 and ac[i]>=ac[i-1] and ac[i]>=ac[i+1]:
            if ac[i]>=(0.6 if lags[i]<=0.5 else 0.65): return float(lags[i])
    return None
def alvo_laco(x):
    """Comprimento (quadros) do laço: um número inteiro de ciclos perto de 0,5 s, ou o ciclo todo (até 2,1 s)."""
    p=periodo_laco(x)
    if p is None or p>2.1: return int(0.5*SR)
    return int(round(max(1,round(0.5/p))*p*SR)) if p<=0.5 else int(round(p*SR))
def _ajustar(y,alvo,laco):
    L=len(y)
    if laco:                                          # laço de 0,5 s com emenda suave (equal-power de 60 ms)
        xf=min(int(0.06*SR),alvo//4); s=int(0.25*SR); seg=y[s:s+alvo+xf]
        if len(seg)<alvo+xf: seg=np.pad(seg,((0,alvo+xf-len(seg)),(0,0)))
        out=seg[:alvo].copy(); t=np.linspace(0,np.pi/2,xf)
        out[:xf]=out[:xf]*np.sin(t)[:,None]+seg[alvo:alvo+xf]*np.cos(t)[:,None]; return out
    if L>=alvo:
        y=y[:alvo].copy(); r=min(alvo//2,int(0.02*SR)); y[-r:]*=np.linspace(1,0,r)[:,None]; return y
    rg=np.random.default_rng(7); return np.concatenate([y,rg.integers(-3,4,size=(alvo-L,2))/32768.0])
def _lacos(atual):
    """ids de batalha com laço no mapa (linha com 4 colunas): o arquivo é um ciclo e não muda de tamanho"""
    r=set(); m=os.path.join(atual,'mapa.txt')
    if os.path.isfile(m):
        for l in open(m).read().split('\n')[1:]:
            p=l.split()
            if len(p)==4 and p[0]=='B': r.add('batalha_'+p[1])
    return r
def _um(args):
    orig,atual,saida,a=args
    x,sr=ler(os.path.join(orig,a+'.wav')); old,so=ler(os.path.join(atual,a+'.wav'))
    if a.startswith('batalha_'):
        # batalha: laço = ciclo do arquivo atual; senão o comprimento do original + 0,05 s (o motor só cala o chip enquanto o novo toca)
        laco=a in _lacos(atual); alvo=len(old) if laco else int((min(len(x)/sr,6)+0.05)*SR)
    else:
        laco=abs(len(old)/so-0.5)<0.01; alvo=alvo_laco(x) if laco else len(old)
    y=_ajustar(sintetizar(x),alvo,laco)
    # 1 bit de dither (-90 dB, inaudível): evita que rampas lentas do fim do som coincidam por acaso com bytes da ROM
    rg=np.random.default_rng(sum(map(ord,a))); y=y+rg.integers(-1,2,size=y.shape)/32768.0
    gravar(os.path.join(saida,a+'.wav'),y); return a
if __name__=='__main__':
    from multiprocessing import Pool
    if len(sys.argv)<4: print(__doc__); sys.exit(2)
    orig,atual,saida=sys.argv[1:4]; os.makedirs(saida,exist_ok=True)
    ids=sys.argv[4:] or sorted(f[:-4] for f in os.listdir(atual) if f.endswith('.wav') and f.startswith('campo_'))
    with Pool(4) as p: feitos=p.map(_um,[(orig,atual,saida,a) for a in ids])
    print(len(feitos),'efeitos gravados em',saida)
