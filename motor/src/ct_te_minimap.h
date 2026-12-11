#ifndef CT_TE_MINIMAP_H
#define CT_TE_MINIMAP_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
/* Discovery only: no inferred terrain or undiscovered destinations. RGB24,
 * independent output buffer, no changes to world or simulation state. */
static inline int CtTeMinimapDraw(const uint8_t* src,uint8_t* out,size_t cap,int w,int h,
 const uint8_t mask[4096],unsigned px,unsigned py,int mode){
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
   if(x<0||y<0||x>=side||y>=side){p[0]=85;p[1]=166;p[2]=171;continue;}
   unsigned mx=(unsigned)x*64/side,my=(unsigned)y*64/side;
   int dx=(int)mx-(int)cx,dy=(int)my-(int)cy;
   if(dx>=-1&&dx<=1&&dy>=-1&&dy<=1){p[0]=255;p[1]=224;p[2]=126;}
   else if(mask[my*64+mx]){p[0]=73;p[1]=156;p[2]=133;}
   else {p[0]=(uint8_t)((p[0]*18+14*82)/100);p[1]=(uint8_t)((p[1]*18+25*82)/100);p[2]=(uint8_t)((p[2]*18+37*82)/100);}
 }
 return 1;
}
#endif
