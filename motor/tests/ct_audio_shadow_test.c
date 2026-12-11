/* Synthetic data only. Verify original output/state, keep-all, drop-all, and no shared shadow. */
#include "../src/sound/mixer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ramA[65536], ramB[65536];
static CtMixerSombra shadow;
static CtMixer a,b;
static int16_t orig[2048], primary[2048], alt[2048];
static void init(void) {
  memset(ramA,0,sizeof ramA); memset(ramB,0,sizeof ramB); memset(&shadow,0,sizeof shadow);
  ct_mixer_init(&a,ramA); ct_mixer_init(&b,ramB);
  CtMixer* mixers[]={&a,&b};
  for(int i=0;i<2;i++){
    CtMixer* m=mixers[i];
    ct_mixer_flags(m,0x3f); /* noise clock, echo writes disabled, no mute */
    ct_mixer_main_volume(m,100,100);
    ct_mixer_noise(m,1);
    ct_mixer_voice_volume(m,0,100,100);
    ct_mixer_voice_key_on(m,0,0,0x1000,0,0,0x7f);
  }
  shadow.keepAdr=0x86; shadow.keepAnd=255;
}
static void compare(int keep) {
  init(); shadow.keepAnd=keep;
  ct_mixer_render(&a,orig,1024);
  ct_mixer_render_sombra(&b,primary,alt,&shadow,1024);
  assert(!memcmp(orig,primary,sizeof orig));
  assert(!memcmp(ramA,ramB,sizeof ramA));
  CtMixer aa=a,bb=b; aa.aram=NULL; bb.aram=NULL;
  assert(!memcmp(&aa,&bb,sizeof aa));
  unsigned nonzero=0;
  for(int i=0;i<2048;i++) nonzero+=orig[i]!=0;
  assert(nonzero>0);
  if(keep==255) assert(!memcmp(orig,alt,sizeof orig));
  else { for(int i=0;i<2048;i++) assert(alt[i]==0); assert(memcmp(orig,alt,sizeof orig)); }
}
int main(void){
  compare(255); compare(0); compare(255);
  puts("shadow: primary PCM and state preserved; keep-all and drop-all distinguishable");
  return 0;
}
