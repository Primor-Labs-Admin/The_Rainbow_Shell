#include "../src/assets.h"
#include "../src/romview.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int CtSpritesOverlay(CtAssets* a,const char* p) { (void)a;(void)p; return 0; }
static unsigned checks;
#define CK(x) do { assert(x); ++checks; } while (0)
static void put(uint8_t* p,uint32_t v) { for(int i=0;i<4;++i)p[i]=(uint8_t)(v>>(8*i)); }
int main(void) {
  enum { IL=CT_MENU_DESC_ITEMS*CT_MENU_DESC_ITEM_WIDTH, TL=CT_MENU_DESC_TECHS*CT_MENU_DESC_TECH_WIDTH };
  static uint8_t b[44+IL+TL];
  memcpy(b,"CTAS",4);put(b+4,3);put(b+8,2);
  put(b+12,CT_ASSET_MENU_DESC);put(b+16,0);put(b+20,44);put(b+24,IL);
  put(b+28,CT_ASSET_MENU_DESC);put(b+32,1);put(b+36,44+IL);put(b+40,TL);
  b[44]='A';b[45]=0xf4;b[44+IL]='B';b[44+IL+1]=0xf1;
  CK(CtAssetsValidate(b,sizeof b));
  CtAssets a={b,sizeof b,3,2};
  CtRomViewUse(&a);
  CK((unsigned char)CtRomViewMenuDesc(0,0)[1]==0xf4);
  CK((unsigned char)CtRomViewMenuDesc(1,0)[1]==0xf1);
  CK(CtRomViewMenuDesc(0,1)!=NULL && !CtRomViewMenuDesc(0,1)[0]);
  CK(!CtRomViewMenuDesc(0,242));CK(!CtRomViewMenuDesc(1,122));
  CK(!CtRomViewMenuDesc(0,-1));CK(!CtRomViewMenuDesc(2,0));
  b[44]='C';CK(CtRomViewMenuDesc(0,0)[0]=='A');b[44]='A';
  CtRomViewUse(NULL);CK(!CtRomViewMenuDesc(0,0));CK(!CtRomViewMenuDesc(1,0));
  b[47]='X';CK(!CtAssetsValidate(b,sizeof b));b[47]=0;
  b[45]=0x80;CK(!CtAssetsValidate(b,sizeof b));b[45]=0xf4;
  memset(b+44,'A',36);CK(!CtAssetsValidate(b,sizeof b));memset(b+44,0,36);
  put(b+40,TL-1);CK(!CtAssetsValidate(b,sizeof b));put(b+40,TL);
  put(b+32,2);CK(!CtAssetsValidate(b,sizeof b));put(b+32,1);
  put(b+28,9);CK(!CtAssetsValidate(b,sizeof b));put(b+28,CT_ASSET_MENU_DESC);
  CK(CtAssetsValidate(b,sizeof b));
  // A baseline container with no optional text remains valid and never activates it.
  put(b+12,9);put(b+28,9);put(b+16,0);put(b+32,1);
  CK(CtAssetsValidate(b,sizeof b));CtRomViewUse(&a);CK(!CtRomViewMenuDesc(0,0));
  printf("CONTROLES DESCRICOES CTAS: %u\n",checks);
  return 0;
}
