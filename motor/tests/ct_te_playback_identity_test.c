#include "sound/external_playback.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"PCM identity FAIL %d: %s\n",__LINE__,#x);exit(1);}}while(0)
int CtAudioExternalActive(const CtAudio* a){(void)a;return 0;}
int CtAudioExternalBegin(CtAudio* a,const uint8_t* m,CtAudioExternalEvent e,void* c){(void)a;(void)m;(void)e;(void)c;return 1;}
int CtAudioExternalHooks(CtAudio* a,CtAudioExternalBefore b,CtAudioExternalAfter f,void* c){(void)a;(void)b;(void)f;(void)c;return 1;}
void CtAudioExternalEnd(CtAudio* a){(void)a;}
int main(int argc,char** argv){
  CK(argc==2);uint8_t empty[32],orig[32],h[32];CK(CtPlaybackEffectiveDigest(NULL,empty));CK(!CtPlaybackEffectiveDigest(NULL,NULL));
  CtPlayback* p=CtPlaybackLoad(argv[1],"base=on");CK(p);CK(CtPlaybackEffectiveDigest(p,orig));CK(memcmp(empty,orig,32));
  const char* keys[]={"order=on","gain=on","loop=on","bytes=on","id=on"};
  for(unsigned i=0;i<5;i++){CtPlayback* q=CtPlaybackLoad(argv[1],keys[i]);CK(q);CK(CtPlaybackEffectiveDigest(q,h));CK((memcmp(h,orig,32)==0)==(i==0));CtPlaybackFree(q);}
  char path[4096];CK(snprintf(path,sizeof path,"%s/base/audio/01.wav",argv[1])>0);CK(remove(path)==0);
  CK(CtPlaybackEffectiveDigest(p,h)&&!memcmp(orig,h,32));CK(!CtPlaybackLoad(argv[1],"base=on"));CtPlaybackFree(p);
  printf("DEV05.16 effective external PCM: %u checks passed\n",checks);return 0;
}
