#include "ct_te_native_visual.h"
#include "ct_te_mmpx.h"
#include "ct_scanlines.h"
#include "ct_te_r11.h"
#include <stdio.h>
#include <stdlib.h>
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"DEV07 FAIL %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
  CtSettings s,old; CtSettingsDefaults(&s);
  CK(CtTeNativeEffects(&s,"original")&&s.renderScale==1&&!s.interpolate&&!s.scanlines);
  for(int k=1;k<=4;k++)for(int l=0;l<2;l++)for(int m=0;m<2;m++)for(int o=0;o<2;o++){
    char token[7];snprintf(token,sizeof token,"v%d_%d%d%d",k,l,m,o);
    CK(CtTeNativeEffects(&s,token));CK(s.renderScale==k&&s.linearFilter==l&&s.interpolate==m&&(s.scaleMode==CT_SCALE_OVERSCAN)==o);
  }
  const char* masks[]={"scanlines","crt_mask","lcd_mask"};for(int i=0;i<3;i++){CK(CtTeNativeEffects(&s,masks[i]));CK(s.scanlines==i+1&&!s.interpolate);}
  CK(CtTeNativeEffects(&s,"mmpx")&&!s.scanlines&&s.renderScale==1);
  old=s;const char* bad[]={NULL,"","v0_000","v5_000","v2_200","v2_00","v2_0000","../../file","crt"};for(unsigned i=0;i<sizeof bad/sizeof *bad;i++){CK(!CtTeNativeEffects(&s,bad[i]));CK(!memcmp(&s,&old,sizeof s));}
  const char* ratios[]={"16:9","16:10","21:9"};for(int i=0;i<3;i++){CK(CtSettingsApplyPresentation(&s,CtTeNativeWideProfile(ratios[i]),0));CK(s.widescreen==i+1&&!s.wideSteamMargins&&!s.sceneAdjust);}
  CK(!CtTeNativeWideProfile("off")&&!CtTeNativeWideProfile("bad")&&!CtTeNativeWideProfile(NULL));
  CK(!CtTeNativeDepthProfile("off")&&!CtTeNativeDepthProfile("bad")&&!CtTeNativeDepthProfile(NULL));
  const char* depth[]={"leve","luz"};Ct25dParams pp;
  static CtMotFrame mot;static uint8_t src[CT_MOT_W*224*3],dst[CT_MOT_W*224*3*4];
  for(unsigned i=0;i<2;i++){
    CK(Ct25dSelect("native",CtTeNativeDepthProfile(depth[i]))&&Ct25dOn(&pp));CK(pp.localLight>0&&pp.sombra>0&&pp.inclinacao>0);
    for(int j=0;j<4;j++){
      const int w=(int[]){256,398,358,522}[j];memset(&mot,0,sizeof mot);mot.valid=1;mot.w=w;mot.bright=15;mot.scene=42;
      for(int y=0;y<224;y++)for(int x=0;x<w;x++){size_t at=(size_t)y*w+x;mot.own[at]=(y<32?CT_MOT_FIXED:CT_MOT_BG1);src[at*3]=35+x%70;src[at*3+1]=50+y%50;src[at*3+2]=90;}
      CK(Ct25dRender(&mot,src,w,1,dst));CK(!memcmp(dst,src,32u*w*3));CK(memcmp(dst+32u*w*3,src+32u*w*3,192u*w*3));
      mot.valid=0;CK(!Ct25dRender(&mot,src,w,1,dst));
    }
  }
  CK(Ct25dSelect(NULL,NULL)&&!Ct25dOn(NULL));
  uint8_t tiny[12]={10,20,30,10,20,30,50,60,70,10,20,30},scaled[48];
  CK(CtTeMmpx2xRgb24Checked(tiny,sizeof tiny,scaled,sizeof scaled,2,2));
  for(int i=0;i<16;i++){int found=0;for(int j=0;j<4;j++)if(!memcmp(scaled+3*i,tiny+3*j,3))found=1;CK(found);}
  for(int i=1;i<=3;i++){uint8_t a[12],b[12];memcpy(a,tiny,sizeof a);CtDisplayMask(b,tiny,2,2,i);CtDisplayMask(a,a,2,2,i);CK(!memcmp(a,b,sizeof a));CK(memcmp(a,tiny,sizeof a));}
  printf("DEV07 native visual presets: %u checks passed\n",checks);return 0;
}
