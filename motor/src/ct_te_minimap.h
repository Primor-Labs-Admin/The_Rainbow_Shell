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
/* Read the current presentation-only preference from the authenticated session.
 * Fixed 6-byte record, no command execution, no game or save mutation.
 * Absent/invalid records retain the startup preference (older hosts compatible). */
static inline char CtTeUiTema(void){  /* A Abalone, M Madreperola, E Time Egg, R Rebirth; 0 = no Abalone interface */
 const char* theme=getenv("TRS_UI_THEME"), *ui=getenv("TRS_UI_ABALONE"), *embed=getenv("TRS_EMBEDDED");
 if(!ui||!embed||strcmp(ui,"1")||strcmp(embed,"1"))return 0;
 char inicial=!theme?'A':!strcmp(theme,"madreperola")?'M':!strcmp(theme,"timeegg")?'E':!strcmp(theme,"rebirth")?'R':'A';
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
 char path[4096]; uint8_t record[6]; struct stat st;
 if(!CtEmbedPath("ui-theme",path))return inicial;
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return inicial;
 int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_size==sizeof record;
 ssize_t n=ok?read(fd,record,sizeof record):-1;
 close(fd);
 if(n==sizeof record&&!memcmp(record,"TRST1",5)&&(record[5]=='A'||record[5]=='M'||record[5]=='E'||record[5]=='R'))return (char)record[5];
#endif
 return inicial;
}
/* The shape of the host's window, width x 1000 / height, from the same session: a fixed 9-byte record ("TRSJ1" and
 * four digits). 0 = absent or out of range. Presentation only: a menu page is laid out as wide as the window. */
static inline int CtTeUiJanela(void){
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
 char path[4096]; uint8_t r[9]; struct stat st;
 if(!CtEmbedEnabled()||!CtEmbedPath("ui-janela",path))return 0;
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return 0;
 int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_size==sizeof r;
 ssize_t n=ok?read(fd,r,sizeof r):-1;
 close(fd);
 if(n==sizeof r&&!memcmp(r,"TRSJ1",5)){
  int v=0; for(int i=5;i<9;i++){ if(r[i]<'0'||r[i]>'9')return 0; v=v*10+r[i]-'0'; }
  if(v>=1000&&v<=6000)return v;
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
