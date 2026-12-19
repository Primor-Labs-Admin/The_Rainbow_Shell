#!/usr/bin/env python3
"""Recria efeitos sonoros por síntese: mede o original (altura, brilho, envelope) e gera uma versão moderna
(48 kHz estéreo, sem serrilhado do chip de 32 kHz). Nada do original é copiado: só números medidos."""
import wave, sys, numpy as np
from scipy.signal import stft, butter, sosfilt, fftconvolve
SR=48000
def ler(p):
    w=wave.open(p); x=np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,w.getnchannels()).astype(float)/32768
    return x.mean(1), w.getframerate()
def gravar(p,y):
    y=np.clip(y,-1,1); a=(y*32767).astype('<i2')
    if a.ndim==1: a=np.stack([a,a],1)
    w=wave.open(p,'wb'); w.setnchannels(2); w.setsampwidth(2); w.setframerate(SR); w.writeframes(a.tobytes()); w.close()
def medir(x,sr,hop=256,n=1024):
    f,t,Z=stft(x,sr,nperseg=n,noverlap=n-hop,boundary=None,padded=False)
    M=np.abs(Z)+1e-9; env=np.sqrt((M**2).sum(0))/np.sqrt(n/2)
    cen=(f[:,None]*M).sum(0)/M.sum(0)
    flat=np.exp(np.log(M).mean(0))/M.mean(0)
    f0=f[M.argmax(0)]; # pico dominante
    # refina: pico só vale se for bem mais forte que a média
    peak=M.max(0)/M.mean(0)
    return t,env,cen,flat,f0,peak
def interp(t,v,tt): return np.interp(tt,t,v)
def sintetizar(x,sr,brilho=1.0,corpo=1.0,sala=0.12,seed=1):
    dur=len(x)/sr; N=int(dur*SR)+int(0.05*SR); tt=np.arange(N)/SR
    t,env,cen,flat,f0,peak=medir(x,sr)
    E=interp(t,env,tt); E=E/(E.max()+1e-9)
    tonal=interp(t,((peak>9)&(f0>150)).astype(float),tt); tonal=np.convolve(tonal,np.ones(400)/400,'same')
    F=interp(t,f0,tt); F=np.where(F<60,60,F)
    ph=2*np.pi*np.cumsum(F)/SR
    ton=np.sin(ph)+0.35*np.sin(2*ph)*brilho+0.15*np.sin(3*ph)*brilho
    # grave de corpo: sub uma oitava abaixo, só onde é tonal e curto
    ton+=0.25*corpo*np.sin(ph/2)
    rng=np.random.default_rng(seed); ru=rng.standard_normal(N)
    C=np.clip(interp(t,cen,tt),200,9000)
    # ruído com filtro varrendo no centroide (blocos de 512 amostras, com costura por interpolação)
    ruido=np.zeros(N); B=512
    for i in range(0,N,B):
        c=float(C[min(i+B//2,N-1)]); lo=max(80,c*0.5); hi=min(20000,c*1.6)
        sos=butter(2,[lo/(SR/2),hi/(SR/2)],'band',output='sos'); ruido[i:i+B]=sosfilt(sos,ru[i:i+B])
    ruido/= (np.abs(ruido).max()+1e-9)
    y=(tonal*ton*0.6+(1-tonal)*ruido)*E
    # graves sozinhos somem em alto-falante pequeno: harmônicos por saturação suave, mantendo o corpo
    if C.mean()<1500: y=np.tanh(3.0*y)/np.tanh(3.0)
    # ataque limpo e fim suave
    a=int(0.002*SR); y[:a]*=np.linspace(0,1,a); r=int(0.02*SR); y[-r:]*=np.linspace(1,0,r)
    # sala curta estéreo
    L=int(0.18*SR); ir=rng.standard_normal((2,L))*np.exp(-np.arange(L)/(0.04*SR)); ir[:,0]=0
    ys=np.stack([y+sala*fftconvolve(y,ir[0])[:N],y+sala*fftconvolve(y,ir[1])[:N]],1)
    ys/= (np.abs(ys).max()+1e-9); return ys*0.85
if __name__=='__main__':
    x,sr=ler(sys.argv[1]); gravar(sys.argv[2],sintetizar(x,sr))
