#include "../src/ct_mods.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint8_t* CtRomViewWritable(long* top) { *top=0; return NULL; }
int CtRomViewHas(long off) { (void)off; return 0; }
void CtRomViewMark(long off,long len) { (void)off; (void)len; }
long CtRomViewMarkedReads(void) { return 0; }

int main(int argc,char** argv) {
  assert(argc==4);
  FILE* f=fopen(argv[1],"rb"); assert(f);
  uint8_t* d=(uint8_t*)malloc(29); assert(d);
  assert(fread(d,1,29,f)==29); fclose(f);
  uint8_t original[29]; memcpy(original,d,29);
  long n=29;
  int r=CtModsOverlay(&d,&n,argv[1]);
  assert(r==atoi(argv[2]));
  assert(n==29);
  assert(d[28]==(uint8_t)atoi(argv[3]));
  if (r<=0) assert(!memcmp(d,original,29));
  free(d);
  printf("overlay %d, byte %s: OK\n",r,argv[3]);
  return 0;
}
