// vis25d.c -- o mod "modo 2.5D": profundidade só no desenho do campo (vis25d.h explica o princípio).
#include "vis25d.h"
#include "ct_25d_nearest.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define H CT_MOT_H

// Generic external depth-rendering capability. No mod identifiers, presets or default effect.
static int g_on;
static Ct25dParams g_p;
static int g_lightScene=-1, g_lightReady=0;
static double g_lightLuma=0.5,g_lightWarm=0.0;
static double lim(double v,double a,double b) { return v<a?a:v>b?b:v; }

int Ct25dSelect(const char* selected,const char* profile) {
  g_on=0; memset(&g_p,0,sizeof g_p); g_lightScene=-1; g_lightReady=0;
  if ((!selected || !*selected) && (!profile || !*profile)) return 1;
  if (!selected || !*selected || !profile || !*profile || strlen(profile)>64) return 0;
  static const unsigned max[15]={40,40,400,100,50,100,100,255,255,255,100,100,100,100,100};
  unsigned v[15]={0};
  const char* p=profile;
  for (int i=0;i<15;i++) {
    if (*p<'0'||*p>'9') return 0;
    const char* first=p;
    while (*p>='0' && *p<='9') {
      if (p-first>=3) return 0;
      v[i]=v[i]*10+(unsigned)(*p++-'0');
    }
    if ((p-first>1 && *first=='0') || v[i]>max[i]) return 0;
    if (i>=10 && !*p) break;
    if (i<14) {if (*p++!=',') return 0;}
    else if (*p) return 0;
  }
  if (!(v[0]||v[1]||v[2]||v[5]||v[6]||v[10]||v[11]||v[12]||v[13]||v[14])) return 0;
  g_p=(Ct25dParams){v[0]/100.0,v[1]/100.0,v[2]/100.0,v[3]/100.0,v[4]/100.0,
      v[5]/100.0,v[6]/100.0,(int)v[7],(int)v[8],(int)v[9],v[11]/100.0,v[12]/100.0,v[13]/100.0,v[14]/100.0,v[10]/100.0};
  g_on=1; return 1;
}
int Ct25dOn(Ct25dParams* p) {
  if (p) *p=g_p;
  return g_on;
}

// Tipo de cada pixel: 0 fixo na tela (caixa, HUD, legenda), 1 mapa, 2 sprite.
static int tipo(const CtMotFrame* m, int i) {
  int o = m->own[i];
  if ((o & 0x7F) >= CT_MOT_SPR) return 2;
  if (o == CT_MOT_FIXED) return m->world[i] ? 1 : 0;
  if (o == CT_MOT_CAPB || o == CT_MOT_CAPF) return 0;
  return 1;
}

/* Conservative light occlusion using the existing front-plane ownership mask.
 * A halo cannot cross a foreground tile or a screen-fixed UI pixel.
 * Only evaluated for a stronger candidate within the existing 12px radius. */
static int haloVisible(const CtMotFrame* m,const uint8_t* kind,int w,int x,int y,int xx,int yy) {
  int dx=abs(xx-x),dy=-abs(yy-y),sx=x<xx?1:-1,sy=y<yy?1:-1,err=dx+dy;
  int source=m->own[y*w+x];
  int front=source==CT_MOT_BG1F||source==CT_MOT_BG2F;
  while(x!=xx||y!=yy){
    int e=2*err;
    if(e>=dy){err+=dy;x+=sx;}
    if(e<=dx){err+=dx;y+=sy;}
    int i=y*w+x,o=m->own[i];
    if(kind[i]==0)return 0;
    if(kind[i]==1 && (o==CT_MOT_BG1F||o==CT_MOT_BG2F) && !front)return 0;
    if(front && kind[i]==1 && o!=source)return 0;
  }
  return 1;
}

static int render(const CtMotFrame* m, const uint8_t* fb, int w, int k, uint8_t* out);
// Na escala 4 o efeito é desenhado em 2 e ampliado 2x2 (medido: 27 ms -> ~10 ms por quadro; o quadro tem 16,7 ms).
int Ct25dRender(const CtMotFrame* m, const uint8_t* fb, int w, int k, uint8_t* out) {
  if (!g_on || !m || !fb || !out || !m->valid || m->w != w || w <= 0 || w > CT_MOT_W || k < 1 || k > 4) return 0;
  if (k != 4) return render(m, fb, w, k, out);
  static uint8_t* tmp; static size_t tmpN;
  size_t n = (size_t)w * 2 * H * 2 * 3;
  if (tmpN < n) { free(tmp); tmp = (uint8_t*)malloc(n); tmpN = tmp ? n : 0; }
  if (!tmp) return render(m, fb, w, k, out);
  if (!render(m, fb, w, 2, tmp)) return 0;
  const int f = k / 2, W2 = w * 2, W = w * k;
  for (int y = 0; y < H * k; y++) {
    uint8_t* o = out + (size_t)y * W * 3; const uint8_t* s = tmp + (size_t)(y / f) * W2 * 3;
    if (y % f) { memcpy(o, out + (size_t)(y - 1) * W * 3, (size_t)W * 3); continue; }
    for (int x = 0; x < W2; x++) for (int r = 0; r < f; r++) memcpy(o + (x * f + r) * 3, s + x * 3, 3);
  }
  return 1;
}
static int render(const CtMotFrame* m, const uint8_t* fb, int w, int k, uint8_t* out) {
  const Ct25dParams* p = &g_p;
  const int N = w * H;
  static uint8_t kind[CT_MOT_W * H];
  static float S[CT_MOT_W * H * 3], T[CT_MOT_W * H * 3], D[CT_MOT_W * H * 3], shade[CT_MOT_W * H];
  for (int i = 0; i < N; i++) {
    kind[i] = (uint8_t)tipo(m, i); shade[i] = 1.0f;
    S[i * 3] = fb[i * 3]; S[i * 3 + 1] = fb[i * 3 + 1]; S[i * 3 + 2] = fb[i * 3 + 2];
  }
  // 0. caixa de cada sprite (pelo dono) e o mapa por baixo dele: o pano do mapa (CtMotFrame.canvas) onde houver, senão o
  //    pixel de mapa mais perto na linha. O mapa fica inteiro (sem buracos) e os sprites são desenhados por cima, em pé.
  enum { NS = CT_MOT_MAXSPR };
  static int x0[NS], x1[NS], y0[NS], y1[NS], cnt[NS];
  for (int s = 0; s < NS; s++) { x0[s] = y0[s] = 1 << 20; x1[s] = y1[s] = -1; cnt[s] = 0; }
  for (int i = 0; i < N; i++) {
    if (kind[i] != 2) continue;
    int s = (m->own[i] & 0x7F) - CT_MOT_SPR; if (s < 0 || s >= NS) { kind[i] = 1; continue; }
    int x = i % w, y = i / w;
    if (x < x0[s]) x0[s] = x; if (x > x1[s]) x1[s] = x; if (y < y0[s]) y0[s] = y; if (y > y1[s]) y1[s] = y; cnt[s]++;
  }
  static uint8_t km[CT_MOT_W * H];                    // tipo para o mapa: 0 fixo, 1 mapa (o que era sprite vira mapa)
  // Nearest original map pixel in each row, two linear passes. Large battle effects
  // can cover almost the whole row: the old per-pixel search was quadratic.
  static int nearest[CT_MOT_W * H];
  for (int y = 0; y < H; y++) Ct25dNearestRow(kind + y * w, w, nearest + y * w);
  for (int y = 0; y < H; y++) for (int x = 0; x < w; x++) {
    int i = y * w + x; km[i] = kind[i] ? 1 : 0;
    if (kind[i] != 2) continue;
    int feito = 0;
    if (m->canvas && m->cW > 0 && m->cH > 0) {
      int ux = m->canvasX0 + x;
      if (ux >= m->mx0 && ux < m->mx1) {
        int cy = (m->canvasY0 + y) % m->cH; if (cy < 0) cy += m->cH;
        int cx = ux % m->cW; if (cx < 0) cx += m->cW;
        const uint8_t* c = m->canvas + ((size_t)cy * m->cW + cx) * 3; int br = m->bright < 0 ? 0 : m->bright > 15 ? 15 : m->bright;
        for (int c3 = 0; c3 < 3; c3++) S[i * 3 + c3] = (float)(c[c3] * br / 15);
        feito = 1;
      }
    }
    if (!feito && nearest[i] >= 0) {
      int j = y * w + nearest[i];
      S[i * 3] = fb[j * 3]; S[i * 3 + 1] = fb[j * 3 + 1]; S[i * 3 + 2] = fb[j * 3 + 2];
    }
  }
  // Estimate the palette once per scene, after the fade, from actual map pixels.
  // Freeze the estimate so scrolling or passing characters cannot pump the grade.
  if (m->scene!=g_lightScene) {
    g_lightScene=m->scene;g_lightReady=0;g_lightLuma=0.5;g_lightWarm=0;
  }
  if (p->sceneLight>0 && !g_lightReady && m->bright==15) {
    double l=0,t=0;int count=0;
    for(int y=0;y<H;y+=4) for(int x=0;x<w;x+=4) {
      int i=y*w+x;if(kind[i]!=1)continue;
      const float* c=S+i*3;
      l+=(c[0]*0.2126+c[1]*0.7152+c[2]*0.0722)/255.0;
      t+=(c[0]-c[2])/255.0;count++;
    }
    if(count>=64 && l/count>0.03) {
      g_lightLuma=lim(l/count,0,1);g_lightWarm=lim(t/count,-0.5,0.5);g_lightReady=1;
    }
  }
  double sceneStrength=g_lightReady?p->sceneLight:0.0;
  double shadowStrength=p->sombra*(1.0+sceneStrength*(g_lightLuma-0.5)*0.4);
  // 1. sombras: elipse suave no pé de cada sprite, sobre o mapa
  if (p->sombra > 0) {
    for (int s = 0; s < NS; s++) {
      if (cnt[s] < 12) continue;
      int bw = x1[s] - x0[s] + 1, bh = y1[s] - y0[s] + 1;
      if (bw > 80 || bh > 96 || bh < 6 || bw < 4) continue;
      double cx = (x0[s] + x1[s] + 1) * 0.5, cy = y1[s] + 0.5, rx = bw * 0.5 + 1.0, ry = rx * 0.35;
      if (ry < 2) ry = 2;
      // peça de um objeto maior (o resto dele logo abaixo do pé) ou pé fora do chão (céu, caixa): sem sombra
      { int outro = 0, mapa = 0, tot = 0;
        for (int y = y1[s] + 1; y <= y1[s] + 3 && y < H; y++) for (int x = x0[s]; x <= x1[s]; x++) {
          int i = y * w + x; tot++;
          if (kind[i] == 2 && (m->own[i] & 0x7F) - CT_MOT_SPR != s) outro++; else if (kind[i] == 1) mapa++; }
        if (!tot || outro * 3 > tot || mapa * 2 < tot) continue; }
      for (int y = (int)(cy - ry); y <= (int)(cy + ry); y++) for (int x = (int)(cx - rx); x <= (int)(cx + rx); x++) {
        if (x < 0 || y < 0 || x >= w || y >= H) continue;
        int i = y * w + x; if (km[i] != 1) continue;
        // A ground contact shadow must not paint over an occluding front tile.
        if(p->localLight>0 && (m->own[i]==CT_MOT_BG1F||m->own[i]==CT_MOT_BG2F))continue;
        double dx = (x + 0.5 - cx) / rx, dy = (y + 0.5 - cy) / ry, d = dx * dx + dy * dy;
        if (d >= 1) continue;
        float f = (float)(1.0 - shadowStrength * 0.55 * (1.0 - d) * (1.0 - d * 0.5));
        // Additional contact core only for profiles explicitly enabling local light.
        // Legacy profiles (localLight=0) retain the exact prior shadow curve.
        if(p->localLight>0 && d<0.30) f*=(float)(1.0-0.12*p->localLight*p->sombra*(1.0-d/0.30));
        if (f < shade[i]) shade[i] = f;
      }
    }
    for (int i = 0; i < N; i++) if (shade[i] < 1) { S[i * 3] *= shade[i]; S[i * 3 + 1] *= shade[i]; S[i * 3 + 2] *= shade[i]; }
  }
  // Sparse highlights in the original map, not sprites or UI. A bounded
  // max-blended halo avoids stacking many nearby bright pixels into white.
  if (p->localLight>0 && m->bright>0) {
    static float halo[CT_MOT_W*H];
    static uint8_t tint[CT_MOT_W*H][3];
    memset(halo,0,(size_t)N*sizeof *halo);
    const int radius=12;
    for(int by=0;by<H;by+=8) for(int bx=0;bx<w;bx+=8) {
      int best=-1;float peak=0;
      for(int y=by;y<by+8 && y<H;y++) for(int x=bx;x<bx+8 && x<w;x++){
        int i=y*w+x;if(kind[i]!=1)continue;
        const uint8_t* c=fb+i*3;
        float l=(54*c[0]+183*c[1]+19*c[2])/256.0f;
        if(l>peak){peak=l;best=i;}
      }
      if(best<0 || peak<212)continue;
      int x=best%w,y=best/w;
      float around=0;int n=0;
      const int dx[4]={-5,5,0,0},dy[4]={0,0,-5,5};
      for(int j=0;j<4;j++){
        int xx=x+dx[j],yy=y+dy[j];
        if(xx<0||xx>=w||yy<0||yy>=H||kind[yy*w+xx]!=1)continue;
        const uint8_t* c=fb+(yy*w+xx)*3;
        around+=(54*c[0]+183*c[1]+19*c[2])/256.0f;n++;
      }
      if(n<3 || peak-around/n<42)continue;
      for(int yy=y-radius;yy<=y+radius;yy++)for(int xx=x-radius;xx<=x+radius;xx++){
        if(xx<0||xx>=w||yy<0||yy>=H)continue;
        int i=yy*w+xx;if(km[i]!=1)continue;
        float d=(float)((xx-x)*(xx-x)+(yy-y)*(yy-y))/(radius*radius);
        if(d>=1)continue;
        float f=(1-d)*(1-d)*(float)p->localLight*((peak-212)/43.0f);
        if(f>halo[i] && haloVisible(m,kind,w,x,y,xx,yy)){
          // Keep the strongest light's hue; do not accumulate overlapping sources.
          halo[i]=f;
          const uint8_t* source=fb+best*3;
          for(int c=0;c<3;c++)tint[i][c]=source[c];
        }
      }
    }
    for(int i=0;i<N;i++)if(km[i]==1&&halo[i]>0){
      // Hue follows the source pixel, with a neutral floor to avoid saturated halos.
      for(int c=0;c<3;c++) S[i*3+c]=(float)lim(S[i*3+c]+halo[i]*(6.0+16.0*tint[i][c]/255.0),0,255);
    }
  }
  // 2. desfoque de profundidade: sigma por linha, só entre pixels de mapa
  float sig[H],weights[H][17]; int radii[H];
  for (int y = 0; y < H; y++) {
    double d = fabs((y + 0.5) / H - p->foco) - p->faixa;
    double r = d <= 0 ? 0 : lim(d / 0.30, 0, 1);
    sig[y] = (float)(p->desfoque * r * r * (3 - 2 * r));
    radii[y]=sig[y]<0.2f?0:(int)ceilf(sig[y]*2);
    for(int d=-radii[y];d<=radii[y];d++)
      weights[y][d+8]=radii[y]?expf(-(float)(d*d)/(2*sig[y]*sig[y])):1.0f;
  }
  // No blur: the old two passes only copied the same values.
  if (p->desfoque == 0) memcpy(D,S,(size_t)N*3*sizeof(float));
  else for (int pass = 0; pass < 2; pass++) {
    const float* src = pass ? T : S; float* dst = pass ? D : T;
    for (int y = 0; y < H; y++) for (int x = 0; x < w; x++) {
      int i = y * w + x;
      float sg = sig[y];
      if (km[i] != 1 || sg < 0.2f) { dst[i * 3] = src[i * 3]; dst[i * 3 + 1] = src[i * 3 + 1]; dst[i * 3 + 2] = src[i * 3 + 2]; continue; }
      int R = radii[y]; float a = 0, r = 0, g = 0, b = 0;
      for (int d = -R; d <= R; d++) {
        int xx = pass ? x : x + d, yy = pass ? y + d : y;
        if (xx < 0 || yy < 0 || xx >= w || yy >= H) continue;
        int j = yy * w + xx; if (km[j] != 1) continue;
        // Do not smear foreground edges into the background in the HD-2D profile.
        int oi=m->own[i],oj=m->own[j];
        int fi=oi==CT_MOT_BG1F||oi==CT_MOT_BG2F;
        int fj=oj==CT_MOT_BG1F||oj==CT_MOT_BG2F;
        if(p->localLight>0 && fi!=fj)continue;
        float wt = weights[y][d+8];
        a += wt; r += wt * src[j * 3]; g += wt * src[j * 3 + 1]; b += wt * src[j * 3 + 2];
      }
      dst[i * 3] = r / a; dst[i * 3 + 1] = g / a; dst[i * 3 + 2] = b / a;
    }
  }
  // Map-only highlight diffusion; never sample UI or composite over fixed pixels.
  if (p->bloom>0) {
    static const int ox[8]={-3,3,0,0,-2,2,-2,2}, oy[8]={0,0,-3,3,-2,-2,2,2};
    for (int y=0;y<H;y++) for (int x=0;x<w;x++) {
      int i=y*w+x;
      float* d=T+i*3;
      const float* src=D+i*3;
      d[0]=src[0];d[1]=src[1];d[2]=src[2];
      if (km[i]!=1) continue;
      float sum[3]={0,0,0};
      for (int q=0;q<8;q++) {
        int xx=x+ox[q], yy=y+oy[q];
        if (xx<0||xx>=w||yy<0||yy>=H) continue;
        int j=yy*w+xx;
        if (km[j]!=1) continue;
        const float* c=D+j*3;
        float l=(c[0]*0.2126f+c[1]*0.7152f+c[2]*0.0722f);
        // A non-emitting texel contributes exactly zero, so do not trace its ray.
        if(l<=190.0f)continue;
        // HD-2D bloom obeys the same visibility constraint as local halos.
        // Legacy profiles retain their original diffusion.
        if(p->localLight>0 && !haloVisible(m,kind,w,xx,yy,x,y))continue;
        float strength=(l-190.0f)/65.0f;
        for(int k3=0;k3<3;k3++) sum[k3]+=c[k3]*strength;
      }
      for(int k3=0;k3<3;k3++) d[k3]=(float)lim(src[k3]+sum[k3]*p->bloom*0.025,0,255);
    }
    memcpy(D,T,(size_t)N*3*sizeof(float));
  }
  // 3. o mapa em perspectiva + névoa + vinheta, na escala k
  const double cx = w * 0.5, a = p->inclinacao, bq = p->escorco;
  const double bri = (m->bright >= 0 && m->bright <= 15) ? m->bright / 15.0 : 1.0;
  const double hzR = p->nevoaR * bri, hzG = p->nevoaG * bri, hzB = p->nevoaB * bri;
  const int W = w * k;
  static uint8_t* frente; static size_t frenteN;      // 1 = o mapa na saída é o primeiro plano (BG1F/BG2F): tapa sprite de trás
  if (frenteN < (size_t)W * H * k) { free(frente); frente = (uint8_t*)malloc((size_t)W * H * k); frenteN = frente ? (size_t)W * H * k : 0; }
  if (!frente) return 0;
  for (int oy = 0; oy < H * k; oy++) {
    double y = (oy + 0.5) / k, v = y / H, fy = v + bq * v * (1 - v);
    double sy = fy * H, s = 1 - a * fy;
    double hz = 0; if (p->foco > 0 && fy < p->foco) { double t = 1 - fy / p->foco; hz = p->nevoa * t * t; }
    double vy = (v - 0.5) * 2;
    for (int ox = 0; ox < W; ox++) {
      double x = (ox + 0.5) / k;
      int px = (int)x, py = (int)y; if (px >= w) px = w - 1; if (py >= H) py = H - 1;
      uint8_t* o = out + ((size_t)oy * W + ox) * 3;
      const int io = py * w + px;
      frente[(size_t)oy * W + ox] = 0;
      if (kind[io] == 0) {                                              // fixo na tela: como o jogo desenhou
        memcpy(o, fb + io * 3, 3);
        continue;
      }
      double sx = cx + (x - cx) * s;
      int nx = (int)floor(sx), ny = (int)floor(sy);
      if (nx < 0) nx = 0; if (nx >= w) nx = w - 1; if (ny < 0) ny = 0; if (ny >= H) ny = H - 1;
      int in = ny * w + nx; double r, g, b; int mapa = 0;
      if (km[in] == 0) { r = fb[io * 3]; g = fb[io * 3 + 1]; b = fb[io * 3 + 2]; }   // cairia na caixa: o pixel de antes
      else {                                                            // mapa: bilinear entre vizinhos de mapa
        int on = m->own[in]; frente[(size_t)oy * W + ox] = (on == CT_MOT_BG1F || on == CT_MOT_BG2F);
        double fx = sx - 0.5, fyy = sy - 0.5; int bx = (int)floor(fx), by = (int)floor(fyy);
        double tx = fx - bx, ty = fyy - by, ws = 0; r = g = b = 0;
        for (int dy = 0; dy < 2; dy++) for (int dx = 0; dx < 2; dx++) {
          int xx = bx + dx, yy = by + dy;
          if (xx < 0) xx = 0; if (xx >= w) xx = w - 1; if (yy < 0) yy = 0; if (yy >= H) yy = H - 1;
          int j = yy * w + xx; if (km[j] != 1) continue;
          double wt = (dx ? tx : 1 - tx) * (dy ? ty : 1 - ty);
          ws += wt; r += wt * D[j * 3]; g += wt * D[j * 3 + 1]; b += wt * D[j * 3 + 2];
        }
        if (ws > 1e-6) { r /= ws; g /= ws; b /= ws; } else { r = D[in * 3]; g = D[in * 3 + 1]; b = D[in * 3 + 2]; }
        mapa = 1;
      }
      if (mapa && hz > 0) { r += (hzR - r) * hz; g += (hzG - g) * hz; b += (hzB - b) * hz; }
      if (mapa && p->luzAmbiente>0) {
        // Restrained warm midtone light, cool shadows; preserve black and fades.
        double lum=(r*0.2126+g*0.7152+b*0.0722)/255.0;
        double glow=4*lum*(1-lum)*p->luzAmbiente;
        double pool=lim(1.0-fabs(v-p->foco)*2.0,0,1);
        r+=glow*(13*pool-3); g+=glow*5*pool; b+=glow*(7-9*pool);
      }
      if (mapa && sceneStrength>0) {
        double l=lim((r*0.2126+g*0.7152+b*0.0722)/255.0,0,1);
        double mid=4*l*(1-l)*sceneStrength;
        double lift=(0.5-g_lightLuma)*16;
        r+=mid*(lift+g_lightWarm*18);
        g+=mid*lift;
        b+=mid*(lift-g_lightWarm*18);
      }
      double vx = (x / w - 0.5) * 2, vg = 1 - p->vinheta * 0.35 * (vx * vx * 0.6 + vy * vy * 0.9);
      r *= vg; g *= vg; b *= vg;
      o[0] = (uint8_t)lim(r + 0.5, 0, 255); o[1] = (uint8_t)lim(g + 0.5, 0, 255); o[2] = (uint8_t)lim(b + 0.5, 0, 255);
    }
  }
  // 4. os sprites em pé: cada um vai inteiro para onde o pé dele caiu no chão inclinado, na escala do pé (perto = maior),
  //    sem entortar; de trás para a frente (pé mais alto primeiro); o primeiro plano do mapa continua tapando quem está atrás.
  int ord[NS], no = 0;
  for (int s = 0; s < NS; s++) if (cnt[s] > 0) ord[no++] = s;
  for (int i = 1; i < no; i++) { int t = ord[i], j = i; while (j > 0 && y1[ord[j - 1]] > y1[t]) { ord[j] = ord[j - 1]; j--; } ord[j] = t; }
  for (int n = 0; n < no; n++) {
    const int s = ord[n];
    const double pfx = (x0[s] + x1[s] + 1) * 0.5, pfy = y1[s] + 1.0;
    // a linha de saída cujo chão é o pé: H*f(v) = pfy (f cresce; busca binária)
    double lo = 0, hi = 1;
    for (int it = 0; it < 40; it++) { double md = (lo + hi) * 0.5; if ((md + bq * md * (1 - md)) * H < pfy) lo = md; else hi = md; }
    const double fyo = (lo + hi) * 0.5, yo = fyo * H, fvo = fyo + bq * fyo * (1 - fyo), so = 1 - a * fvo;
    const double xo = cx + (pfx - cx) / so, mag = 1.0 / so;
    int X0 = (int)floor((xo + (x0[s] - pfx) * mag) * k), X1 = (int)ceil((xo + (x1[s] + 1 - pfx) * mag) * k);
    int Y0 = (int)floor((yo + (y0[s] - pfy) * mag) * k), Y1 = (int)ceil(yo * k);
    for (int oy = Y0; oy < Y1; oy++) {
      if (oy < 0 || oy >= H * k) continue;
      double vy = ((oy + 0.5) / k / H - 0.5) * 2;
      for (int ox = X0; ox < X1; ox++) {
        if (ox < 0 || ox >= W) continue;
        double sxp = pfx + ((ox + 0.5) / k - xo) / mag, syp = pfy + ((oy + 0.5) / k - yo) / mag;
        int ix = (int)floor(sxp), iy = (int)floor(syp);
        if (ix < x0[s] || ix > x1[s] || iy < y0[s] || iy > y1[s]) continue;
        int i = iy * w + ix;
        if (kind[i] != 2 || (m->own[i] & 0x7F) - CT_MOT_SPR != s) continue;
        int px = (int)((ox + 0.5) / k), py = (int)((oy + 0.5) / k); if (px >= w) px = w - 1; if (py >= H) py = H - 1;
        if (kind[py * w + px] == 0) continue;                          // a caixa e o que é fixo ficam por cima
        if (frente[(size_t)oy * W + ox] && !(m->own[i] & CT_MOT_FRONT)) continue;
        double vx = ((ox + 0.5) / k / w - 0.5) * 2, vg = 1 - p->vinheta * 0.35 * (vx * vx * 0.6 + vy * vy * 0.9);
        uint8_t* o = out + ((size_t)oy * W + ox) * 3;
        o[0] = (uint8_t)lim(fb[i * 3] * vg + 0.5, 0, 255); o[1] = (uint8_t)lim(fb[i * 3 + 1] * vg + 0.5, 0, 255);
        o[2] = (uint8_t)lim(fb[i * 3 + 2] * vg + 0.5, 0, 255);
      }
    }
  }
  return 1;
}

