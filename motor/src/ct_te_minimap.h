#ifndef CT_TE_MINIMAP_H
#define CT_TE_MINIMAP_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "ct_abalone_embed.h"
/* Discovery only: no inferred terrain or undiscovered destinations. RGB24,
 * independent output buffer, no changes to world or simulation state. */
static inline int CtTeMinimapDrawPalette(const uint8_t* src,uint8_t* out,size_t cap,int w,int h,
 const uint8_t mask[4096],unsigned px,unsigned py,int mode,int palette){
 /* Per palette: border, player, visited, unseen (18% of the scene shows through). 0 Abalone, 1 Madreperola, 2 Time Egg. */
 static const uint8_t cores[3][4][3]={
  {{85,166,171},{255,224,126},{73,156,133},{14,25,37}},
  {{156,120,75},{212,183,124},{96,181,171},{16,21,30}},
  {{169,121,60},{255,217,138},{108,116,196},{10,13,36}}};
 const uint8_t (*k)[3]=cores[palette==1||palette==2?palette:0];
 if(!src||!out||src==out||!mask||w<128||h<128||w>8192||h>8192||mode<1||mode>2||px>=2048||py>=2048)return 0;
 size_t bytes=(size_t)w*h*3;if(cap<bytes)return 0;
 int side=(mode==2?h*3/4:h/3);if(side>w-12)side=w-12;if(side<64)side=64;
 int border=h/112;if(border<2)border=2;
 int x0=mode==2?(w-side)/2:w-side-border*3,y0=mode==2?(h-side)/2:border*3;
 if(x0<border||y0<border||x0+side+border>w||y0+side+border>h)return 0;
 memcpy(out,src,bytes);
 unsigned cx=px/32,cy=py/32;
 for(int y=-border;y<side+border;y++)for(int x=-border;x<side+border;x++){
   uint8_t* p=out+((size_t)(y+y0)*w+x+x0)*3;
   if(x<0||y<0||x>=side||y>=side){memcpy(p,k[0],3);continue;}
   unsigned mx=(unsigned)x*64/side,my=(unsigned)y*64/side;
   int dx=(int)mx-(int)cx,dy=(int)my-(int)cy;
   if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1)memcpy(p,k[1],3);
   else if(mask[my*64+mx])memcpy(p,k[2],3);
   else for(int c=0;c<3;c++)p[c]=(uint8_t)((p[c]*18+k[3][c]*82)/100);
 }
 return 1;
}
/* The little map's points as last drawn, kept while the ground and the size stay the same: only the player moves. */
typedef struct { uint8_t* pix; int mw,mh; uint8_t mundo[384*256*3]; } CtTeMinimapPronto;
static inline const uint8_t* CtTeMinimapPontos(CtTeMinimapPronto* m,const uint8_t* mundo,int mw,int mh){
 const int igual=m->pix&&m->mw==mw&&m->mh==mh;
 if(igual&&!memcmp(m->mundo,mundo,sizeof m->mundo))return m->pix;
 if(!igual){
  uint8_t* novo=(uint8_t*)realloc(m->pix,(size_t)mw*mh*3);if(!novo){free(m->pix);m->pix=NULL;return NULL;}
  m->pix=novo;m->mw=mw;m->mh=mh;
 }
 memcpy(m->mundo,mundo,sizeof m->mundo);
 uint8_t* p=m->pix;
 for(int y=0;y<mh;y++)for(int x=0;x<mw;x++,p+=3){
  int u=(x*2+1)*384*128/mw-128,v=(y*2+1)*256*128/mh-128;if(u<0)u=0;if(v<0)v=0;if(u>383*256)u=383*256;if(v>255*256)v=255*256;
  const int ui=u>>8,vi=v>>8,fu=u&255,fv=v&255,un=ui<383?3:0,vn=vi<255?384*3:0; const uint8_t* q=mundo+((size_t)vi*384+ui)*3;
  for(int c=0;c<3;c++)p[c]=(uint8_t)(((q[c]*(256-fu)+q[c+un]*fu)*(256-fv)+(q[c+vn]*(256-fu)+q[c+vn+un]*fu)*fv)>>16);
 }
 return m->pix;
}
/* The little map in the top left corner: the whole world (384 x 256 points, `mundo`) in a framed window, the player on it.
 * Each point of the window is the mean of the four nearest of the world. src == out draws on the picture itself, with no
 * copy of it; 0 = nothing drawn. */
static inline int CtTeMinimapMundo(CtTeMinimapPronto* pronto,const uint8_t* src,uint8_t* out,size_t cap,int w,int h,const uint8_t* mundo,unsigned px,unsigned py,int palette){
 static const uint8_t cores[3][3][3]={{{85,166,171},{9,22,34},{255,224,126}},{{156,120,75},{24,30,40},{255,226,160}},{{169,121,60},{12,15,42},{255,217,138}}};   /* frame, its dark line, player */
 const uint8_t (*k)[3]=cores[palette==1||palette==2?palette:0];
 if(!pronto||!src||!out||!mundo||w<128||h<128||w>8192||h>8192||px>=1536||py>=1024)return 0;
 const size_t bytes=(size_t)w*h*3;if(cap<bytes)return 0;
 const int mh=h/4,mw=mh*3/2,b=h/224>0?h/224:1,x0=h/28,y0=h/28,r=b*3;   /* (r: the cut corners) */
 if(x0+mw+b*3>w)return 0;
 const uint8_t* pontos=CtTeMinimapPontos(pronto,mundo,mw,mh);if(!pontos)return 0;
 if(out!=src)memcpy(out,src,bytes);
 for(int y=-b*3;y<mh+b*3;y++)for(int x=-b*3;x<mw+b*3;x++){
  uint8_t* p=out+((size_t)(y+y0)*w+x+x0)*3; const int ex=x<mw-1-x?x:mw-1-x,ey=y<mh-1-y?y:mh-1-y,e=ex<ey?ex:ey;
  if(ex+ey<r-b*6)continue;
  if(e< -b*2||(e>=-b&&e<0)||ex+ey<r-b*4){for(int c=0;c<3;c++)p[c]=(uint8_t)((p[c]*40+k[1][c]*215)/255);continue;}
  if(e<0||ex+ey<r-b*2){memcpy(p,k[0],3);continue;}
  const int fim=ey<r-b*2?mw-(r-b*2-ey):mw;   /* (the rest of the row, up to the cut corner) */
  memcpy(p,pontos+((size_t)y*mw+x)*3,(size_t)(fim-x)*3);x=fim-1;
 }
 const int cx=x0+(int)(px*(unsigned)mw/1536),cy=y0+(int)(py*(unsigned)mh/1024),R=b*3;
 for(int y=-R-b;y<=R+b;y++)for(int x=-R-b;x<=R+b;x++){ const int d=abs(x)+abs(y); if(d>R+b||cx+x<x0||cy+y<y0||cx+x>=x0+mw||cy+y>=y0+mh)continue;
  memcpy(out+((size_t)(cy+y)*w+cx+x)*3,d>R?k[1]:k[2],3); }
 return 1;
}
/* Read the current presentation-only preference from the authenticated session.
 * Fixed 6-byte record, no command execution, no game or save mutation.
 * Absent/invalid records retain the startup preference (older hosts compatible). */
static inline char CtTeUiTema(void){  /* A Abalone, M Madreperola, E Time Egg, R Rebirth; 0 = no Abalone interface */
 const char* theme=getenv("TRS_UI_THEME"), *ui=getenv("TRS_UI_ABALONE"), *embed=getenv("TRS_EMBEDDED");
 if(!ui||!embed||strcmp(ui,"1")||strcmp(embed,"1"))return 0;
 char inicial=!theme?'A':!strcmp(theme,"madreperola")?'M':!strcmp(theme,"timeegg")?'E':!strcmp(theme,"rebirth")?'R':'A';
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#ifdef CT_WIN_POSIX
 static _Thread_local uint64_t lida; static _Thread_local char valor; uint64_t marca=0;
 { const char* dir=getenv("TRS_SESSION_DIR"); const int tem=dir?ct_win_pasta_tem(dir,"ui-theme",CT_PASTA_LOGO,&marca):-1;
   if(tem==0)return inicial;
   if(marca&&marca==lida)return valor; }   /* (the same file as last time: not opened again) */
#endif
 char path[4096]; uint8_t record[6]; struct stat st;
 if(!CtEmbedPath("ui-theme",path))return inicial;
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return inicial;
 int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_size==sizeof record;
 ssize_t n=ok?read(fd,record,sizeof record):-1;
 close(fd);
 if(n==sizeof record&&!memcmp(record,"TRST1",5)&&(record[5]=='A'||record[5]=='M'||record[5]=='E'||record[5]=='R')){
#ifdef CT_WIN_POSIX
  lida=marca;valor=(char)record[5];
#endif
  return (char)record[5];
 }
#endif
 return inicial;
}
/* The shape of the host's window, width x 1000 / height, from the same session: a fixed 9-byte record ("TRSJ1" and
 * four digits). 0 = absent or out of range. Presentation only: a menu page is laid out as wide as the window. */
static inline int CtTeUiJanela(void){
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
 if(!CtEmbedEnabled())return 0;
#ifdef CT_WIN_POSIX
 static _Thread_local uint64_t lida; static _Thread_local int valor; uint64_t marca=0;
 { const char* dir=getenv("TRS_SESSION_DIR"); const int tem=dir?ct_win_pasta_tem(dir,"ui-janela",CT_PASTA_LOGO,&marca):-1;
   if(tem==0)return 0;
   if(marca&&marca==lida)return valor; }
#endif
 char path[4096]; uint8_t r[9]; struct stat st;
 if(!CtEmbedPath("ui-janela",path))return 0;
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return 0;
 int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_size==sizeof r;
 ssize_t n=ok?read(fd,r,sizeof r):-1;
 close(fd);
 if(n==sizeof r&&!memcmp(r,"TRSJ1",5)){
  int v=0; for(int i=5;i<9;i++){ if(r[i]<'0'||r[i]>'9')return 0; v=v*10+r[i]-'0'; }
  if(v>=1000&&v<=6000){
#ifdef CT_WIN_POSIX
   lida=marca;valor=v;
#endif
   return v;
  }
 }
#endif
 return 0;
}
/* The minimap has three palettes. Rebirth has none: its host draws the map itself (CtUiMapa). */
static inline int CtTeMinimapTheme(void){ char t=CtTeUiTema(); return t=='M'?1:t=='E'?2:0; }
static inline int CtTeMinimapDraw(const uint8_t* src,uint8_t* out,size_t cap,int w,int h,
 const uint8_t mask[4096],unsigned px,unsigned py,int mode){
 return CtTeMinimapDrawPalette(src,out,cap,w,h,mask,px,py,mode,CtTeMinimapTheme());
}
#endif
