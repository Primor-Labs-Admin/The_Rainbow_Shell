#include "voz.h"
#include "sprite_png.h"
#include "menu_wide.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"external identity FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static void show(const char* label,const uint8_t h[32]){printf("%s ",label);for(int i=0;i<32;i++)printf("%02x",h[i]);puts("");}
int main(int argc,char** argv){
  CK(argc>=2);uint8_t h[32],a[32],b[32];unsigned missing=999,active=999;
  if(!strcmp(argv[1],"voice")){
    CK(argc==4);CK(!CtVozEffectiveDigest(h,&missing,&active));
    CK(!CtVozEffectiveDigest(NULL,&missing,&active));CtVozOpcao(1);CtVozInit(8000);
    if(!strcmp(argv[2],"invalid")){CK(!CtVozEffectiveDigest(h,&missing,&active));goto end;}
    CK(CtVozEffectiveDigest(a,&missing,&active));CK(active==0);
    if(!strcmp(argv[2],"empty")){CK(missing==0);CK(!CtVozLigado());show("empty",a);goto end;}
    CK(missing==2);show("pending",a);CK(CtVozEffectiveDigest(b,&missing,&active)&&!memcmp(a,b,32));
    CtVozAcao(0,0,1,0);CK(CtVozEffectiveDigest(h,&missing,&active));
    if(!strcmp(argv[2],"failed")){CK(missing==2&&active==0);CK(memcmp(a,h,32));show("failed",h);goto end;}
    CK(missing==1&&active==1);CK(memcmp(a,h,32));
    int16_t mix[20000]={0};CtVozMix(mix,10000);CK(CtVozEffectiveDigest(b,&missing,&active));CK(active==0&&missing==1);CK(!memcmp(b,h,32));
    CK(CtVozConfere()==0);CK(CtVozEffectiveDigest(h,&missing,&active));CK(!missing&&!active);CK(memcmp(b,h,32));show("ready",h);
    CK(remove(argv[3])==0);CK(CtVozEffectiveDigest(b,&missing,&active)&&!memcmp(b,h,32));
    CtVozOpcao(0);CK(CtVozEffectiveDigest(b,&missing,&active)&&memcmp(b,h,32));
  }else if(!strcmp(argv[1],"sprite")){
    CK(argc==4);CtAssets assets;CK(CtAssetsOpen(&assets,argv[2]));CK(CtSpritesRegistryDigest(&assets,a));show("registry",a);
    CK(!CtSpritesRegistryDigest(NULL,h));CK(!CtSpritesRegistryDigest(&assets,NULL));
    CK(CtSpriteNewId("alpha")>=0&&CtSpriteNewId("beta")>=0);CK(CtSpriteNewId("missing")==-1);
    CK(remove(argv[3])==0);CK(CtSpritesRegistryDigest(&assets,h)&&!memcmp(a,h,32));
    uint32_t n=0;const uint8_t* v=CtAssetGet(&assets,CT_ASSET_SPRITE,(uint32_t)CtSpriteNewId("alpha"),&n);CK(v&&n>52);
    ((uint8_t*)v)[52]^=1;CK(CtSpritesRegistryDigest(&assets,h)&&memcmp(h,a,32));((uint8_t*)v)[52]^=1;
    CK(CtSpritesRegistryDigest(&assets,h)&&!memcmp(a,h,32));
    CtAssets bad=assets;bad.count++;CK(!CtSpritesRegistryDigest(&bad,h));
    bad=assets;bad.len=12;CK(!CtSpritesRegistryDigest(&bad,h));
    CtAssetsClose(&assets);CK(!CtSpritesRegistryDigest(&assets,h));
    setenv("CT_SPRITES","0",1);CK(CtAssetsOpen(&assets,argv[2]));CK(CtSpriteNewId("alpha")==-1);CK(CtSpritesRegistryDigest(&assets,b)&&memcmp(a,b,32));show("neutral",b);CtAssetsClose(&assets);
  }else if(!strcmp(argv[1],"menu")){
    CK(argc==4);CtMenuWideSetDir(NULL);CK(CtMenuWideResourceDigest(a));show("neutral",a);
    CtMenuWideSetDir(argv[2]);CK(!CtMenuWideResourceDigest(h));CK(CtMenuWideReady());CK(CtMenuWideResourceDigest(h)&&memcmp(h,a,32));show("menu",h);
    CK(remove(argv[3])==0);CK(CtMenuWideResourceDigest(b)&&!memcmp(h,b,32));
    CtMenuWideSetDir(NULL);CK(CtMenuWideResourceDigest(b)&&!memcmp(b,a,32));
    CtMenuWideSetDir(argv[2]);CK(!CtMenuWideReady());CK(!CtMenuWideResourceDigest(b));CtMenuWideSetDir(NULL);
  }else CK(0);
end: printf("external fixture checks: %u\n",checks);return 0;
}
