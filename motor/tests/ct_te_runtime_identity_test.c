#include <stdio.h>
#include "ct_te_runtime_identity.h"
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"DEV05.14 runtime FAIL line %d: %s\n",__LINE__,#x);return 1;}}while(0)
int main(void){
  uint8_t a[32],b[32],zero[32]={0};CK(CtTeRunningExeDigest(a));CK(memcmp(a,zero,32));CK(CtTeRunningExeDigest(b)&&!memcmp(a,b,32));CK(!CtTeRunningExeDigest(NULL));
  printf("EXE_SHA256 ");for(int i=0;i<32;i++)printf("%02x",a[i]);puts("");
  CtTeRuntimeValues r={1,0,1,1,0,0,48000,800,100,1},s;
  CK(CtTeRuntimeDigest(&r,a));CK(CtTeRuntimeDigest(&r,b)&&!memcmp(a,b,32));
#define CH(field) do{s=r;s.field^=1;CK(CtTeRuntimeDigest(&s,b)&&memcmp(a,b,32));}while(0)
  CH(interactive);CH(no_pace);CH(embedded);CH(rule_audio);CH(sync_free);CH(sound_instant);CH(audio_hz);CH(samples_per_frame);s=r;s.ui_opacity=99;CK(CtTeRuntimeDigest(&s,b)&&memcmp(a,b,32));CH(ui_abalone);
#undef CH
  s=r;s.audio_hz=-1;CK(!CtTeRuntimeDigest(&s,b)&&!memcmp(b,zero,32));s=r;s.samples_per_frame=-1;CK(!CtTeRuntimeDigest(&s,b));s=r;s.ui_opacity=101;CK(!CtTeRuntimeDigest(&s,b));s=r;s.rule_audio=2;CK(!CtTeRuntimeDigest(&s,b));CK(!CtTeRuntimeDigest(NULL,b));CK(!CtTeRuntimeDigest(&r,NULL));
  SDL_setenv("SDL_VIDEODRIVER","dummy",1);CK(SDL_Init(SDL_INIT_VIDEO)==0);CK(CtTeRuntimeDigest(&r,b)&&memcmp(a,b,32));SDL_Quit();
  printf("DEV05.14 build/runtime: %u checks passed\n",checks);return 0;
}
