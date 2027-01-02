/* Palette-only minimap regression, no game data. */
#include "ct_te_minimap.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static void ppm(const char* dir,const char* name,int mode,int w,int h,const uint8_t* pic){
 char path[4096];snprintf(path,sizeof path,"%s/map_%s_%d_%dx%d.ppm",dir,name,mode,w,h);
 FILE* f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",w,h);
 assert(fwrite(pic,1,(size_t)w*h*3,f)==(size_t)w*h*3);assert(!fclose(f));
}
static void theme_record(const char* dir,const char* record){
 char path[4096];snprintf(path,sizeof path,"%s/ui-theme",dir);
 FILE* f=fopen(path,"wb");assert(f);
 assert(fwrite(record,1,strlen(record),f)==strlen(record));assert(!fclose(f));
}
/* The world map in the corner as it was first drawn, all of it on every frame: what the kept points must still give. */
static int mundo_ref(const uint8_t* src,uint8_t* out,size_t cap,int w,int h,const uint8_t* mundo,unsigned px,unsigned py,int palette){
 static const uint8_t cores[3][3][3]={{{85,166,171},{9,22,34},{255,224,126}},{{156,120,75},{24,30,40},{255,226,160}},{{169,121,60},{12,15,42},{255,217,138}}};   /* frame, its dark line, player */
 const uint8_t (*k)[3]=cores[palette==1||palette==2?palette:0];
 if(!src||!out||src==out||!mundo||w<128||h<128||w>8192||h>8192||px>=1536||py>=1024)return 0;
 const size_t bytes=(size_t)w*h*3;if(cap<bytes)return 0;
 const int mh=h/4,mw=mh*3/2,b=h/224>0?h/224:1,x0=h/28,y0=h/28,r=b*3;   /* (r: the cut corners) */
 if(x0+mw+b*3>w)return 0;
 memcpy(out,src,bytes);
 for(int y=-b*3;y<mh+b*3;y++)for(int x=-b*3;x<mw+b*3;x++){
  uint8_t* p=out+((size_t)(y+y0)*w+x+x0)*3; const int ex=x<mw-1-x?x:mw-1-x,ey=y<mh-1-y?y:mh-1-y,e=ex<ey?ex:ey;
  if(ex+ey<r-b*6)continue;
  if(e< -b*2||(e>=-b&&e<0)||ex+ey<r-b*4){for(int c=0;c<3;c++)p[c]=(uint8_t)((p[c]*40+k[1][c]*215)/255);continue;}
  if(e<0||ex+ey<r-b*2){memcpy(p,k[0],3);continue;}
  int u=(x*2+1)*384*128/mw-128,v=(y*2+1)*256*128/mh-128;if(u<0)u=0;if(v<0)v=0;if(u>383*256)u=383*256;if(v>255*256)v=255*256;
  const int ui=u>>8,vi=v>>8,fu=u&255,fv=v&255,un=ui<383?3:0,vn=vi<255?384*3:0; const uint8_t* q=mundo+((size_t)vi*384+ui)*3;
  for(int c=0;c<3;c++)p[c]=(uint8_t)(((q[c]*(256-fu)+q[c+un]*fu)*(256-fv)+(q[c+vn]*(256-fu)+q[c+vn+un]*fu)*fv)>>16);
 }
 const int cx=x0+(int)(px*(unsigned)mw/1536),cy=y0+(int)(py*(unsigned)mh/1024),R=b*3;
 for(int y=-R-b;y<=R+b;y++)for(int x=-R-b;x<=R+b;x++){ const int d=abs(x)+abs(y); if(d>R+b||cx+x<x0||cy+y<y0||cx+x>=x0+mw||cy+y>=y0+mh)continue;
  memcpy(out+((size_t)(cy+y)*w+cx+x)*3,d>R?k[1]:k[2],3); }
 return 1;
}
static int mundo_igual(void){
 static const int tam[][2]={{256,224},{398,224},{796,448},{1592,896},{1024,896},{131,128},{522,224},{100,100}};
 static uint8_t mundo[384*256*3]; static CtTeMinimapPronto pronto; unsigned s=7; int checks=0;
 for(size_t k=0;k<sizeof mundo;k++){s=s*1103515245u+12345u;mundo[k]=(uint8_t)(s>>16);}
 for(int volta=0;volta<2;volta++)for(size_t j=0;j<sizeof tam/sizeof *tam;j++){
  const int w=tam[j][0],h=tam[j][1]; const size_t n=(size_t)w*h*3; uint8_t *src=malloc(n),*a=malloc(n),*b=malloc(n); assert(src&&a&&b);
  for(size_t k=0;k<n;k++){s=s*1103515245u+12345u;src[k]=(uint8_t)(s>>16);}
  for(int q=0;q<24;q++){
   const unsigned px=q==0?0:q==1?1535:(unsigned)(q*397)%1536,py=q==0?0:q==1?1023:(unsigned)(q*211)%1024; const int cor=q%4;
   if(q%6==5)mundo[(size_t)(q*7919)%sizeof mundo]^=0x55;   /* the ground changes: the kept points must follow */
   const int ra=mundo_ref(src,a,n,w,h,mundo,px,py,cor),rb=CtTeMinimapMundo(&pronto,src,b,n,w,h,mundo,px,py,cor);
   assert(ra==rb);if(ra)assert(!memcmp(a,b,n));checks++;
   memcpy(b,src,n);assert(CtTeMinimapMundo(&pronto,b,b,n,w,h,mundo,px,py,cor)==ra);assert(!memcmp(b,ra?a:src,n));checks++;
  }
  assert(!CtTeMinimapMundo(&pronto,src,b,n-1,w,h,mundo,1,1,0)&&!CtTeMinimapMundo(&pronto,src,b,n,w,h,NULL,1,1,0));checks++;
  free(src);free(a);free(b);
 }
 free(pronto.pix);return checks;
}
int main(int argc,char**argv){
 assert(argc==2);
 const int widths[]={256,398,358,522},h=224;
 uint8_t mask[4096]={0},before[4096];mask[0]=1;mask[1]=1;mask[64]=1;
 memcpy(before,mask,sizeof mask);
 char session[]="/tmp/trs-map-theme-XXXXXX";assert(mkdtemp(session));
 assert(!setenv("TRS_SESSION_DIR",session,1));
 char record[4096];snprintf(record,sizeof record,"%s/ui-theme",session);
 int checks=mundo_igual();
 for(int j=0;j<4;j++){
  int w=widths[j];size_t n=(size_t)w*h*3;
  uint8_t *src=malloc(n),*a=malloc(n),*b=malloc(n),*c=malloc(n),*e=malloc(n);
  assert(src&&a&&b&&c&&e);for(size_t k=0;k<n;k++)src[k]=(uint8_t)(k%83+20);
  for(int mode=1;mode<=2;mode++){
   assert(CtTeMinimapDrawPalette(src,a,n,w,h,mask,320,320,mode,0));
   assert(CtTeMinimapDrawPalette(src,b,n,w,h,mask,320,320,mode,1));
   assert(CtTeMinimapDrawPalette(src,e,n,w,h,mask,320,320,mode,2));
   assert(memcmp(a,e,n)&&memcmp(b,e,n));checks++;
   assert(memcmp(a,b,n)&&!memcmp(mask,before,sizeof mask));checks++;
   int side=mode==2?h*3/4:h/3;if(side>w-12)side=w-12;if(side<64)side=64;
   int border=h/112;if(border<2)border=2;
   int x0=mode==2?(w-side)/2:w-side-border*3,y0=mode==2?(h-side)/2:border*3;
   size_t edge=((size_t)(y0-border)*w+x0)*3;
   assert(a[edge]==85&&a[edge+1]==166&&a[edge+2]==171);
   assert(e[edge]==169&&e[edge+1]==121&&e[edge+2]==60);checks++;
   assert(b[edge]==156&&b[edge+1]==120&&b[edge+2]==75);checks++;
   size_t visit=((size_t)y0*w+x0)*3;
   assert(a[visit]==73&&b[visit]==96&&b[visit+1]==181&&b[visit+2]==171);checks++;
   int p=(10*side+63)/64;size_t pos=((size_t)(y0+p)*w+x0+p)*3;
   assert(a[pos]==255&&b[pos]==212&&b[pos+1]==183&&b[pos+2]==124);checks++;
   for(int y=0;y<h;y++)for(int x=0;x<w;x++){
    if(x>=x0-border&&x<x0+side+border&&y>=y0-border&&y<y0+side+border)continue;
    size_t k=((size_t)y*w+x)*3;assert(!memcmp(src+k,a+k,3)&&!memcmp(src+k,b+k,3)&&!memcmp(src+k,e+k,3));
   }checks++;
   unsetenv("TRS_UI_THEME");unsetenv("TRS_UI_ABALONE");unsetenv("TRS_EMBEDDED");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   setenv("TRS_UI_THEME","madreperola",1);setenv("TRS_EMBEDDED","1",1);
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   setenv("TRS_UI_ABALONE","1",1);
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,b,n));checks++;
   setenv("TRS_UI_THEME","timeegg",1);
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,e,n));checks++;
   setenv("TRS_UI_THEME","unknown",1);
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   /* Same native process, same frame, switch repeatedly in both directions. */
   setenv("TRS_UI_THEME","madreperola",1);
   theme_record(session,"TRST1A");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   theme_record(session,"TRST1M");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,b,n));checks++;
   theme_record(session,"TRST1A");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   theme_record(session,"TRST1E");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,e,n));checks++;
   theme_record(session,"TRST1M");
   unsetenv("TRS_UI_ABALONE");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   setenv("TRS_UI_ABALONE","1",1);
   setenv("TRS_UI_THEME","",1);
   theme_record(session,"TRST1Mextra");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   theme_record(session,"TRST1X");
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   assert(!unlink(record));assert(!symlink("/dev/zero",record));
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   assert(!unlink(record));assert(!mkfifo(record,0600));
   assert(CtTeMinimapDraw(src,c,n,w,h,mask,320,320,mode)&&!memcmp(c,a,n));checks++;
   assert(!unlink(record));
   assert(!memcmp(mask,before,sizeof mask));checks++;
   ppm(argv[1],"abalone",mode,w,h,a);ppm(argv[1],"madreperola",mode,w,h,b);ppm(argv[1],"timeegg",mode,w,h,e);
  }
  assert(!CtTeMinimapDrawPalette(src,c,n,w,h,mask,320,320,0,1));
  assert(!CtTeMinimapDrawPalette(src,c,n-1,w,h,mask,320,320,1,1));checks+=2;
  free(src);free(a);free(b);free(c);free(e);
 }
 assert(!rmdir(session));unsetenv("TRS_SESSION_DIR");
 printf("MADRE_R06_MAP checks=%d failures=0\n",checks);return 0;
}
