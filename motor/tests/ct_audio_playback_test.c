#include "../src/sound/external_playback.h"
#include "../src/settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static CtAudioExternalBefore pre;
static CtAudioExternalAfter post;
static CtAudioExternalEvent ev;
static void* ctx;
int CtAudioExternalActive(const CtAudio* a){(void)a;return 0;}
int CtAudioExternalBegin(CtAudio* a,const uint8_t* m,CtAudioExternalEvent e,void* c){(void)a;(void)m;ev=e;ctx=c;return 1;}
int CtAudioExternalHooks(CtAudio* a,CtAudioExternalBefore b,CtAudioExternalAfter f,void* c){(void)a;pre=b;post=f;ctx=c;return 1;}
void CtAudioExternalEnd(CtAudio* a){(void)a;}
CtSettings* CtSettingsGet(void){static CtSettings s;s.musicExternalVolume=s.effectsExternalVolume=100;return &s;}
int main(int argc,char** argv){
  assert(argc==2);assert(!CtPlaybackLoad(argv[1],"../x=on"));
  assert(!CtPlaybackLoad(argv[1],"missing=on"));
  assert(!CtPlaybackLoad(argv[1],"broken=on"));
  assert(!CtPlaybackLoad(argv[1],"test=on,other=on"));
  CtPlayback* p=CtPlaybackLoad(argv[1],"test=on");assert(p);
  assert(CtPlaybackAttach(p,(CtAudio*)p));assert(pre&&post&&ev);
  static uint8_t r[65536];uint8_t m=0,d=0;int16_t lr[2]={0,0};
  r[0x80]=1;r[0x53]=1;r[0x4d]=r[0xf161]=255;
  pre(ctx,r,&m,&d);assert(m==1&&d==0);post(ctx,r,lr);assert(lr[0]==1000&&lr[1]==1000);
  assert(!CtPlaybackEffectsBusy(p,r)); /* music is not an effect */
  r[0x80]=2;pre(ctx,r,&m,&d);assert(m==0&&d==0);lr[0]=lr[1]=0;post(ctx,r,lr);assert(!lr[0]&&!lr[1]);
  r[0x86]=0xc0;r[0xf163]=255;ev(ctx,0,3,128,0,0);pre(ctx,r,&m,&d);assert(d==0xc0);post(ctx,r,lr);assert(lr[0]>900&&lr[1]==1000);
  assert(CtPlaybackEffectsBusy(p,r));
  r[0x86]=0;assert(!CtPlaybackEffectsBusy(p,r));
  r[0x86]=0xc0;assert(CtPlaybackEffectsBusy(p,r));
  for(int i=0;i<3;i++) {lr[0]=lr[1]=0;post(ctx,r,lr);}
  assert(!CtPlaybackEffectsBusy(p,r)); /* no looping effects */
  ev(ctx,0,3,128,0,0);assert(CtPlaybackEffectsBusy(p,r));
  ev(ctx,0,0xffff,0,-1,0);pre(ctx,r,&m,&d);assert(d==0);assert(!CtPlaybackEffectsBusy(p,r));
  CtPlaybackFree(p);
  /* More than the old 128-row limit: 256 battle + 44 field effects (the technique sounds need ~170 rows). */
  CtPlayback* big=CtPlaybackLoad(argv[1],"big=on");assert(big);
  assert(CtPlaybackAttach(big,(CtAudio*)big));ev(ctx,0,0xFF,128,1,0);r[0x86]=0xc0;assert(CtPlaybackEffectsBusy(big,r));
  CtPlaybackFree(big);
  assert(!CtPlaybackLoad(argv[1],"dup=on")); /* a repeated id is still refused */
  puts("external playback: invalid profiles, music selection, effect start/stop and 300-row map passed");return 0;
}
