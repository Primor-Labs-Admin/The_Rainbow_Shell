/* Synthetic differential test: compile baseline vis25d with renamed public
 * symbols, compare pixels for every profile, aspect and scale. No game data. */
#include "vis25d.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int Baseline25dSelect(const char*,const char*);
int Baseline25dRender(const CtMotFrame*,const uint8_t*,int,int,uint8_t*);
static CtMotFrame m;
static uint8_t fb[CT_MOT_W*CT_MOT_H*3];
static uint8_t a[sizeof fb*16], b[sizeof fb*16];
int main(void){
  const int widths[]={256,358,398,544};
  const char *profiles[]={
    "10,12,0,62,22,55,16,200,214,236,45",
    "10,12,0,62,22,55,16,200,214,236,45,30,40,50,60",
    "20,22,240,64,16,75,28,200,214,236,70,90,80,70,60"
  };
  unsigned checks=0;
  for(unsigned wi=0;wi<sizeof widths/sizeof *widths;wi++){
    int w=widths[wi];
    memset(&m,0,sizeof m);m.valid=1;m.w=w;m.bright=15;m.scene=wi;
    for(int y=0;y<CT_MOT_H;y++)for(int x=0;x<w;x++){
      size_t i=(size_t)y*w+x;
      m.own[i]=y<20?CT_MOT_FIXED:x%53<8?CT_MOT_BG1F:
        (y>90&&y<110&&x>30&&x<55)?CT_MOT_SPR:CT_MOT_BG1;
      for(int c=0;c<3;c++)fb[3*i+c]=(uint8_t)((x*13+y*17+c*31)^(x*y));
    }
    for(unsigned p=0;p<sizeof profiles/sizeof *profiles;p++){
      assert(Ct25dSelect("fixture=on",profiles[p]));
      assert(Baseline25dSelect("fixture=on",profiles[p]));
      for(int k=1;k<=4;k++){
        assert(Ct25dRender(&m,fb,w,k,a));
        assert(Baseline25dRender(&m,fb,w,k,b));
        assert(!memcmp(a,b,(size_t)w*CT_MOT_H*3*k*k));
        checks++;
      }
    }
  }
  printf("25d: %u exact RGB comparisons against baseline\n",checks);
  return 0;
}
