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
 const uint8_t mask[4096],unsigned px,unsigned py,int mode,int madre){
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
   if(x<0||y<0||x>=side||y>=side){p[0]=madre?156:85;p[1]=madre?120:166;p[2]=madre?75:171;continue;}
   unsigned mx=(unsigned)x*64/side,my=(unsigned)y*64/side;
   int dx=(int)mx-(int)cx,dy=(int)my-(int)cy;
   if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1){p[0]=madre?212:255;p[1]=madre?183:224;p[2]=madre?124:126;}
   else if(mask[my*64+mx]){p[0]=madre?96:73;p[1]=madre?181:156;p[2]=madre?171:133;}
   else {p[0]=(uint8_t)((p[0]*18+(madre?16:14)*82)/100);p[1]=(uint8_t)((p[1]*18+(madre?21:25)*82)/100);p[2]=(uint8_t)((p[2]*18+(madre?30:37)*82)/100);}
 }
 return 1;
}
/* Read the current presentation-only preference from the authenticated session.
 * Fixed 6-byte record, no command execution, no game or save mutation.
 * Absent/invalid records retain the startup preference (older hosts compatible). */
static inline char CtTeUiTema(void){  /* A Abalone, M Madreperola, R Rebirth; 0 = no Abalone interface */
 const char* theme=getenv("TRS_UI_THEME"), *ui=getenv("TRS_UI_ABALONE"), *embed=getenv("TRS_EMBEDDED");
 if(!ui||!embed||strcmp(ui,"1")||strcmp(embed,"1"))return 0;
 char inicial=!theme?'A':!strcmp(theme,"madreperola")?'M':!strcmp(theme,"rebirth")?'R':'A';
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
 char path[4096]; uint8_t record[6]; struct stat st;
 if(!CtEmbedPath("ui-theme",path))return inicial;
 int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
 if(fd<0)return inicial;
 int ok=!fstat(fd,&st)&&S_ISREG(st.st_mode)&&st.st_uid==geteuid()&&st.st_size==sizeof record;
 ssize_t n=ok?read(fd,record,sizeof record):-1;
 close(fd);
 if(n==sizeof record&&!memcmp(record,"TRST1",5)&&(record[5]=='A'||record[5]=='M'||record[5]=='R'))return (char)record[5];
#endif
 return inicial;
}
/* The minimap has two palettes. Rebirth has none: its host draws the map itself (CtUiMapa). */
static inline int CtTeMinimapTheme(void){ return CtTeUiTema()=='M'; }
static inline int CtTeMinimapDraw(const uint8_t* src,uint8_t* out,size_t cap,int w,int h,
 const uint8_t mask[4096],unsigned px,unsigned py,int mode){
 return CtTeMinimapDrawPalette(src,out,cap,w,h,mask,px,py,mode,CtTeMinimapTheme());
}
#endif
