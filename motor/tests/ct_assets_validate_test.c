#include "../src/assets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int CtSpritesOverlay(CtAssets* a,const char* p) { (void)a;(void)p; return 0; }
static void put(uint8_t* p,uint32_t v) { for(int i=0;i<4;++i)p[i]=(uint8_t)(v>>(8*i)); }
int main(void) {
  uint8_t b[48]={0}; memcpy(b,"CTAS",4); put(b+4,3);put(b+8,2);
  put(b+12,9);put(b+16,1);put(b+20,44);put(b+24,2);
  put(b+28,9);put(b+32,2);put(b+36,46);put(b+40,2);
  assert(CtAssetsValidate(b,sizeof b));
  for(int i=0;i<48;++i)assert(!CtAssetsValidate(b,i));
  put(b+32,1); assert(!CtAssetsValidate(b,sizeof b)); put(b+32,2);
  put(b+36,45); assert(!CtAssetsValidate(b,sizeof b)); put(b+36,46);
  put(b+20,12); assert(!CtAssetsValidate(b,sizeof b)); put(b+20,44);
  put(b+40,0xffffffffu); assert(!CtAssetsValidate(b,sizeof b));put(b+40,2);
  put(b+4,2); assert(!CtAssetsValidate(b,sizeof b));put(b+4,3);
  put(b+8,0xffffffffu);assert(!CtAssetsValidate(b,sizeof b));put(b+8,2);
  assert(CtAssetsValidate(b,sizeof b));
  put(b+4,1); assert(!CtAssetsValidate(b,sizeof b));
  assert(CtAssetsValidateVersion(b,sizeof b,1));
  puts("58 controles CTAS nativo OK");
  return 0;
}
