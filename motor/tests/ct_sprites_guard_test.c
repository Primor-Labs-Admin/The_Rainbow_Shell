#include "../src/assets.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char** argv) {
  assert(argc==2);
  unsigned char b[29]={'C','T','A','S',3,0,0,0,1,0,0,0,9,0,0,0,1,0,0,0,28,0,0,0,1,0,0,0,1};
  FILE* f=fopen(argv[1],"wb");assert(f);assert(fwrite(b,1,29,f)==29);fclose(f);
  CtAssets a;
  setenv("CT_SPRITES","0",1);setenv("CT_SPRITES_MODS","/nonexistent",1);
  assert(CtAssetsOpen(&a,argv[1]));CtAssetsClose(&a);
  setenv("CT_SPRITES","selected",1);unsetenv("CT_SPRITES_MODS");
  assert(!CtAssetsOpen(&a,argv[1]));
  setenv("CT_SPRITES_MODS","/nonexistent",1);setenv("CT_SPRITES_DIR","/nonexistent",1);
  assert(!CtAssetsOpen(&a,argv[1]));
  setenv("CT_SPRITES","0",1);
  assert(CtAssetsOpen(&a,argv[1]));CtAssetsClose(&a);
  puts("4 controles nativos sprites: OK");
  return 0;
}
