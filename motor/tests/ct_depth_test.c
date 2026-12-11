#include "../src/vis25d.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static CtMotFrame m;
static unsigned char fb[256*224*3],out[256*224*3*4];
int main(void) {
  const char* light="10,12,120,62,22,55,16,200,214,236,45";
  const char* strong="20,22,240,64,16,75,28,200,214,236,70";
  m.valid=1;m.w=256;m.bright=15;
  for(int y=0;y<224;++y)for(int x=0;x<256;++x) {
    int i=y*256+x;m.own[i]=y<32?CT_MOT_FIXED:CT_MOT_BG1;
    fb[3*i]=(unsigned char)x;fb[3*i+1]=(unsigned char)y;fb[3*i+2]=(unsigned char)(x^y);
  }
  assert(!Ct25dOn(NULL)); assert(!Ct25dRender(&m,fb,256,1,out));
  assert(!Ct25dSelect("",light)); assert(!Ct25dOn(NULL));
  assert(Ct25dSelect("fixture=on",light));
  assert(Ct25dRender(&m,fb,256,1,out));
  assert(!memcmp(fb,out,32*256*3));
  assert(memcmp(fb+32*256*3,out+32*256*3,192*256*3));
  unsigned char sample[3];memcpy(sample,out+1000*3+32*256*3,3);
  assert(Ct25dSelect("fixture=on",strong));
  assert(Ct25dRender(&m,fb,256,1,out));
  assert(!memcmp(fb,out,32*256*3));
  assert(memcmp(fb+32*256*3,out+32*256*3,192*256*3));
  assert(memcmp(sample,out+1000*3+32*256*3,3));
  assert(Ct25dRender(&m,fb,256,2,out));
  for(int y=0;y<64;y++)for(int x=0;x<512;x++)
    assert(!memcmp(out+(y*512+x)*3,fb+((y/2)*256+x/2)*3,3));
  m.valid=0; assert(!Ct25dRender(&m,fb,256,1,out));m.valid=1;
  assert(!Ct25dRender(&m,fb,255,1,out));assert(!Ct25dRender(&m,fb,256,5,out));
  const char* bad[]={"","0,0,0,0,0,0,0,0,0,0,0","41,12,120,62,22,55,16,200,214,236,45","10,12,120,62,22,55,16,256,214,236,45","010,12,120,62,22,55,16,200,214,236,45","NaN","10,12,120,62,22,55,16,200,214,236,45,1,1,1,1,1","10,12,120,62,22,55,16,200,214,236,45,101","10,12,120,62,22,55,16,200,214,236,45,1,","10,12,120,62,22,55,16,200,214,236,"};
  /* Since HD2D R03 (e464b21, 09/12/2026) the profile takes 11 to 15 values: the 4 after the 11th are the optional
   * map-only light terms. 12 and 15 values are valid; 16 values, an optional term over 100 or a trailing comma are not. */
  assert(Ct25dSelect("fixture=on","10,12,120,62,22,55,16,200,214,236,45,1"));
  assert(Ct25dSelect("fixture=on","10,12,120,62,22,55,16,200,214,236,45,1,2,3,4"));
  for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){assert(Ct25dSelect("fixture=on",light));assert(!Ct25dSelect("fixture=on",bad[i]));assert(!Ct25dOn(NULL));}
  assert(Ct25dSelect("fixture=on",light));assert(Ct25dSelect(NULL,NULL));assert(!Ct25dOn(NULL));
  puts("Profundidade: controles de render sintético, pixels fixos, seleção e negativos OK");
  return 0;
}
