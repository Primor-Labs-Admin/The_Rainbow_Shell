#define _POSIX_C_SOURCE 200809L
#include "ct_voxel_live.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <time.h>
#define MAX 1024
static uint8_t tex[MAX*MAX*3],front[MAX*MAX],shape[64*64],height[64*64],rgb[398*224*3];
static float depth[398*224];
static CtMotFrame mot;
static double ms(void){struct timespec t;assert(!clock_gettime(CLOCK_MONOTONIC,&t));return t.tv_sec*1000.0+t.tv_nsec/1e6;}
/* Deliberately artificial map: a checker lawn, gravel cross and brick blocks. */
static void fixture(int n){
  int m=n*16;
  memset(shape,0,sizeof shape);memset(front,0,sizeof front);
  for(int y=0;y<n;y++)for(int x=0;x<n;x++){
    int dx=x-n/2,dy=y-n/2;
    int solid=(dx>=-8&&dx<=-3&&dy>=-5&&dy<=-3)||(dx>=3&&dx<=7&&dy>=2&&dy<=4)||
              ((x%7==1)&&(y%6==1)&&abs(dx)>2&&abs(dy)>2);
    shape[y*n+x]=(uint8_t)solid;
    for(int j=0;j<16;j++)for(int k=0;k<16;k++){
      size_t p=(size_t)(y*16+j)*m+x*16+k;
      int g=(j*17+k*13+x*5+y*7)%13;
      if(solid){int line=(j%4==0)||((k+(j/4%2)*4)%8==0);tex[p*3]=(uint8_t)(line?84:151+g);tex[p*3+1]=(uint8_t)(line?61:101+g);tex[p*3+2]=(uint8_t)(line?50:81+g);front[p]=1;}
      else if(abs(dx)<=1||abs(dy)<=1){tex[p*3]=(uint8_t)(176+g);tex[p*3+1]=(uint8_t)(150+g);tex[p*3+2]=(uint8_t)(110+g);}
      else {tex[p*3]=(uint8_t)(44+g);tex[p*3+1]=(uint8_t)(94+g+(x+y)%2*9);tex[p*3+2]=(uint8_t)(55+g);}
    }
  }
}
static void actors(int n,int w){
  int m=n*16;mot.valid=1;mot.w=w;mot.cW=mot.cH=m;mot.camX=m/2-w/2;mot.camY=m/2-112;mot.nspr=4;mot.nspx=0;
  for(int i=0;i<mot.nspr;i++){
    int wx=m/2+(i-1)*20,wy=m/2+(i%2)*16;mot.sprKey[i]=i;mot.sprX[i]=wx;mot.sprY[i]=wy;
    for(int dy=-22;dy<0;dy++)for(int dx=-6;dx<6;dx++){
      if(dy>-7 && (dx==-1||dx==0))continue;
      if(dy<-14 && (dx<-4||dx>3))continue;
      int head=dy<-14,edge=dx==-6||dx==5||dy==-22;
      int r=head?218:edge?24:34+i*39,g=head?174:edge?25:87+i*18,b=head?112:edge?35:203-i*30;
      CtMotSpritePixel(&mot,wx-mot.camX+dx,wy-mot.camY+dy,r,g,b,CT_MOT_SPR+i);
    }
  }
}
static void ppm(const char *path,const uint8_t *p,int w,int h){FILE *f=fopen(path,"wb");assert(f);fprintf(f,"P6\n%d %d\n255\n",w,h);assert(fwrite(p,3,(size_t)w*h,f)==(size_t)w*h);assert(!fclose(f));}
int main(int argc,char **argv){
  for(int n=16;n<=64;n*=2){
    fixture(n);
    for(int w=256;w<=398;w+=142){
      actors(n,w);
      int m=n*16;
      CtVoxelSurface s={tex,(size_t)m*m*3,height,(size_t)n*n,n,n};
      CtVoxelView v={rgb,sizeof rgb,depth,sizeof depth/sizeof *depth,w,224,0,0,0,0};
      double sum=0,worst=0;
      for(int k=0;k<120;k++){
        double t=ms();
        assert(CtVoxelBuildHeights(shape,(size_t)n*n,front,(size_t)m*m,n,n,height,sizeof height));
        assert(CtVoxelViewSetup(&v,&s,m/2+(k%15)-7,m/2,.75f));
        assert(CtVoxelSurfaceRender(&v,&s));assert(CtVoxelLiveSprites(&v,&s,&mot));
        double dt=ms()-t;sum+=dt;if(dt>worst)worst=dt;
      }
      printf("VOXEL SYNTHETIC: %dx%d cells, %dx224, 120 frames, mean=%.3f ms worst=%.3f ms\n",n,n,w,sum/120,worst);
    }
  }
  if(argc==2){
    int n=32,m=n*16,w=398;fixture(n);actors(n,w);
    CtVoxelSurface s={tex,(size_t)m*m*3,height,(size_t)n*n,n,n};
    CtVoxelView v={rgb,sizeof rgb,depth,sizeof depth/sizeof *depth,w,224,0,0,0,0};
    assert(CtVoxelBuildHeights(shape,(size_t)n*n,front,(size_t)m*m,n,n,height,sizeof height));
    char path[1024];
    for(int y=0;y<224;y++)for(int x=0;x<w;x++)memcpy(rgb+((size_t)y*w+x)*3,tex+((size_t)(y+mot.camY)*m+x+mot.camX)*3,3);
    for(int k=0;k<mot.nspx;k++){int x=mot.spx[k].x,y=mot.spx[k].y;if(x>=0&&x<w&&y>=0&&y<224){size_t p=((size_t)y*w+x)*3;rgb[p]=mot.spx[k].r;rgb[p+1]=mot.spx[k].g;rgb[p+2]=mot.spx[k].b;}}
    snprintf(path,sizeof path,"%s/2d.ppm",argv[1]);ppm(path,rgb,w,224);
    float p[3]={.55f,.75f,.90f};
    for(int i=0;i<3;i++){
      assert(CtVoxelViewSetup(&v,&s,m/2,m/2,p[i]));assert(CtVoxelSurfaceRender(&v,&s));assert(CtVoxelLiveSprites(&v,&s,&mot));
      snprintf(path,sizeof path,"%s/voxel%d.ppm",argv[1],i+1);ppm(path,rgb,w,224);
    }
  }
  return 0;
}
