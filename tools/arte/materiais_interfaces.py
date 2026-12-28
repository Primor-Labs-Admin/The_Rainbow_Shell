# Materials of the two interfaces, made from height fields (no picture generator): brass and enamel for the Time Egg,
# mother-of-pearl cut from the project's own Abalone art for the Abalone.
import numpy as np, sys
from PIL import Image, ImageFilter
P=sys.argv[1]; rng=np.random.default_rng(1995)
def blur(a,r): 
    from numpy.fft import rfft2,irfft2
    h,w=a.shape; y=np.fft.fftfreq(h)[:,None]; x=np.fft.rfftfreq(w)[None]; return irfft2(rfft2(a)*np.exp(-2*(np.pi*r)**2*(x*x+y*y)),a.shape)
def shade(H,k,base,hi,lo,spec=26,amb=.5):
    gy,gx=np.gradient(H); n=np.dstack([-gx*k,-gy*k,np.ones_like(H)]); n/=np.linalg.norm(n,axis=2,keepdims=True)
    L=np.array([-.45,-.72,.55]); L/=np.linalg.norm(L); d=np.clip(n@L,0,1); hv=L+np.array([0,0,1]); hv/=np.linalg.norm(hv); s=np.clip(n@hv,0,1)**spec
    base,hi,lo=[np.array(c)/255. for c in(base,hi,lo)]; t=np.clip((d-.28)/.62,0,1)[...,None]
    return lo*(1-t)+base*t*(1-.35*t)+hi*(.35*t*t)+s[...,None]*.42*hi
BR=((176,134,74),(255,226,165),(52,34,18))
def save(rgb,a,n): Image.fromarray((np.clip(np.dstack([rgb,a]),0,1)*255+.5).astype('u1'),'RGBA').save(f'{P}/{n}',optimize=True)
def rr(N,M,r,ins=0,ss=1):   # signed distance to a rounded rectangle, negative inside
    y,x=np.mgrid[0:N,0:M]+.5; qx=np.abs(x-M/2)-(M/2-ins-r); qy=np.abs(y-N/2)-(N/2-ins-r)
    return np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-r
# brass bezel (9-slice, 256, border 48): a raised lip, a groove, a thin inner step and a slotted screw in each corner
N=256; d=-rr(N,N,20,3); lip=np.exp(-((d-6)/4.2)**2)*7+np.exp(-((d-15.5)/1.7)**2)*2.4-np.exp(-((d-11.4)/1.2)**2)*2.2
brush=blur(rng.normal(size=(N,N)),1); y,x=np.mgrid[0:N,0:N]
H=lip+.18*brush; a=np.clip(d+.5,0,1)*np.clip(18.5-d,0,1)
for cx in(25,N-26):
    for cy in(25,N-26):
        q=np.hypot(x-cx,y-cy); m=q<8.5; dome=np.sqrt(np.clip(1-(q/9.5)**2,0,1))*6
        an=.6+cx*.7+cy*.31; sl=np.abs((x-cx)*np.sin(an)-(y-cy)*np.cos(an)); H=np.where(q<9,dome-4.2*np.exp(-(sl/1.1)**4)*(q<7.6),H); a=np.maximum(a,np.clip(9-q,0,1))
save(shade(H,.62,*BR),a,'molduras/egg_aro_latao.png')
# selection plate (9-slice 192x64, border 14): brushed along, bevelled, darker so the letters read
A,B=64,192; d=-rr(A,B,6,1); br=np.repeat(rng.normal(size=(A,1)),B,1)*.16+blur(rng.normal(size=(A,B)),.7)*.10
H=np.clip(d,0,4)*1.3+.26*br; c=shade(H,.55,(150,112,58),(250,216,150),(58,38,18),40); save(c,np.clip(d+.5,0,1),'molduras/egg_placa_latao.png')
# guilloche enamel, seamless 512: engine-turned rosettes under midnight blue
N=512; y,x=np.mgrid[0:N,0:N]/N; H=np.zeros((N,N))
for ox,oy in((0,0),(.5,.5)):
    dx=(x-ox+.5)%1-.5; dy=(y-oy+.5)%1-.5; r=np.hypot(dx,dy); th=np.arctan2(dy,dx); w=np.clip((.37-r)/.03,0,1)
    H+=w*np.sin(2*np.pi*(r*34+.32*np.sin(12*th)))
H+=(np.abs(H)<1e-6)*.4*np.sin(2*np.pi*32*(x+y)); g=np.gradient(H)[0]*.5+np.gradient(H)[1]*.35
c=np.array([19,28,54])/255.*(1+g[...,None]*.42)+np.array([20,30,52])/255.*np.clip(g,0,1)[...,None]*.35
save(c,np.ones((N,N)),'molduras/egg_esmalte.png')
# dial ring for the portraits (256): brass ring with sixty minute marks
N=256; y,x=np.mgrid[0:N,0:N]-N/2+.5; r=np.hypot(x,y); th=np.arctan2(y,x)
H=np.exp(-((r-119)/4.5)**2)*7+np.exp(-((r-98)/2.6)**2)*4; H+=.15*brush[:N,:N]
c=shade(H,.6,*BR); f=(r>100.5)&(r<112); c=np.where(f[...,None],np.array([14,20,38])/255.,c)
k=np.round(th/(2*np.pi)*60); dist=np.abs(th-k*2*np.pi/60)*r; big=(k%5==0); mk=np.clip(np.where(big,1.7,.8)-dist+.5,0,1)*((r>(np.where(big,101.5,106)))&(r<111))
c=c*(1-mk[...,None])+np.array([226,190,120])/255.*mk[...,None]; save(c,np.clip(126-r,0,1)*np.clip(r-95,0,1),'molduras/egg_aro_mostrador.png')
# clock hand (cursor, 160x64, points right): a breguet hand
A,B=64,160; y,x=np.mgrid[0:A,0:B]+.5; cy=32; bar=np.where((x>16)&(x<150),np.interp(x,[16,100,150],[3.2,2.6,.4]),-1)
s=bar-np.abs(y-cy); e=np.hypot(x-112,y-cy); s=np.maximum(s,np.minimum(12-e,e-6.2)); s=np.maximum(s,9-np.hypot(x-14,y-cy)); tip=np.where((x>122)&(x<156),np.interp(x,[122,128,156],[2,6,.2]),-1)-np.abs(y-cy); s=np.maximum(s,tip)
save(shade(np.clip(s,0,3)*1.7,.6,(196,150,84),*BR[1:]),np.clip(s+.5,0,1),'molduras/egg_ponteiro.png')
# nacre, from the project's own art: the inside of the shell of menu_abalone_inicio, laid along a seamless strip
v=np.asarray(Image.open(f'{P}/fundos/menu_abalone_inicio.jpg').convert('RGB'),float)/255
s=v[330:420,1130:1530]; w=s.shape[1]; f=60; ramp=np.linspace(0,1,f)[None,:,None]; t=s[:,:w-f].copy(); t[:,:f]=t[:,:f]*ramp+s[:,w-f:]*(1-ramp)
m=t.mean(axis=(0,1)); t=np.clip((t-m)*1.35+m*.4+.42,0,1); Image.fromarray((t*255).astype('u1')).resize((1024,64),Image.LANCZOS).save(f'{P}/molduras/abalone_nacar.png')
