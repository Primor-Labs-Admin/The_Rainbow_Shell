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
int main(int argc,char**argv){
 assert(argc==2);
 const int widths[]={256,398,358,522},h=224;
 uint8_t mask[4096]={0},before[4096];mask[0]=1;mask[1]=1;mask[64]=1;
 memcpy(before,mask,sizeof mask);
 char session[]="/tmp/trs-map-theme-XXXXXX";assert(mkdtemp(session));
 assert(!setenv("TRS_SESSION_DIR",session,1));
 char record[4096];snprintf(record,sizeof record,"%s/ui-theme",session);
 int checks=0;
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
