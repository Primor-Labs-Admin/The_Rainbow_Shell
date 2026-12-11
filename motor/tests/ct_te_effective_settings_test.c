#include <stdio.h>
#include <stddef.h>
#include "ct_te_effective_settings.h"
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"DEV05.14 settings FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
  CtSettings a,b;uint8_t base[32],digest[32],zero[32]={0};CtSettingsDefaults(&a);
  CK(CtTeSettingsDigest(&a,base));CK(memcmp(base,zero,32));
  b=a;CK(CtTeSettingsDigest(&b,digest)&&!memcmp(base,digest,32));
#define CH(field) do{b=a;b.field^=1;CK(CtTeSettingsDigest(&b,digest)&&memcmp(base,digest,32));}while(0)
  CH(fullscreen);CH(windowScale);CH(scaleMode);CH(baseScaleMode);CH(aspect);CH(scanlines);
  CH(linearFilter);CH(renderScale);CH(interpolate);CH(widescreen);CH(wideSteamMargins);CH(fillBottomLines);
  CH(sceneAdjust);CH(sideObjects);CH(vsync);CH(backend);CH(musicExternalVolume);CH(effectsExternalVolume);
  CH(voiceVolume);CH(volume);CH(mute);CH(vozes);CH(padStick);CH(touchPad);CH(touchOpacity);CH(touchScale);
  CH(sync);CH(instantUploads);CH(idioma);
  for(int i=0;i<CT_BTN_COUNT;i++){for(int j=0;j<CT_BIND_KEYS;j++)CH(keys[i][j]);CH(pad[i]);}
#undef CH
  b=a;memset(b.renderDriver+1,0x7f,sizeof b.renderDriver-1);memset(b.sceneRules,0x55,sizeof b.sceneRules);
  CK(CtTeSettingsDigest(&b,digest)&&!memcmp(base,digest,32));
  strcpy(b.renderDriver,"software");CK(CtTeSettingsDigest(&b,digest)&&memcmp(base,digest,32));
  memset(b.renderDriver,'x',sizeof b.renderDriver);CK(!CtTeSettingsDigest(&b,digest)&&!memcmp(digest,zero,32));
  b=a;b.widescreen=CT_WIDE_16_9;
  CK(CtSettingsApplySceneRules(&b,"100,1,32;42,3,-16;42,0,0"));CK(CtTeSettingsDigest(&b,base));
  CtSettings c=b;CK(CtSettingsApplySceneRules(&c,"42,0,0;42,3,-16;100,1,32"));CK(CtTeSettingsDigest(&c,digest)&&!memcmp(base,digest,32));
  c=b;c.sceneRules[0].value++;CK(CtTeSettingsDigest(&c,digest)&&memcmp(base,digest,32));
  c=b;c.sceneRules[0]=c.sceneRules[1];CK(!CtTeSettingsDigest(&c,digest)&&!memcmp(digest,zero,32));
  c=b;c.sceneRuleCount=-1;CK(!CtTeSettingsDigest(&c,digest));c.sceneRuleCount=129;CK(!CtTeSettingsDigest(&c,digest));
  c=b;c.sceneRules[0].loc=1024;CK(!CtTeSettingsDigest(&c,digest));c=b;c.sceneRules[0].kind=4;CK(!CtTeSettingsDigest(&c,digest));
  c=b;c.sceneRules[0].value=4097;CK(!CtTeSettingsDigest(&c,digest));c=b;c.sceneRules[1].value=-129;CK(!CtTeSettingsDigest(&c,digest));
  c=b;c.sceneRules[2].value=1;CK(!CtTeSettingsDigest(&c,digest));
  c=b;c.sceneRuleCount=128;for(int i=0;i<128;i++)c.sceneRules[i]=(CtSceneRule){127-i,1,i};
  CK(CtTeSettingsDigest(&c,base));for(int i=0;i<64;i++){CtSceneRule r=c.sceneRules[i];c.sceneRules[i]=c.sceneRules[127-i];c.sceneRules[127-i]=r;}
  CK(CtTeSettingsDigest(&c,digest)&&!memcmp(base,digest,32));
  CK(!CtTeSettingsDigest(NULL,digest)&&!memcmp(digest,zero,32));CK(!CtTeSettingsDigest(&a,NULL));
  printf("DEV05.14 effective settings: %u checks passed\n",checks);return 0;
}
