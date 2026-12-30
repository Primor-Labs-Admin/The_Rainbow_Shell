#define _POSIX_C_SOURCE 200809L
#include "../motor/src/sound/external_playback.h"
#include "../motor/src/settings.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
/* Actual external loader and callbacks; stub only the SPC/host registration. */
struct CtAudio {int active;};
static CtSettings settings;
static CtAudioExternalEvent ev;
static CtAudioExternalBefore before;
static CtAudioExternalAfter after;
static void* ctx;
CtSettings* CtSettingsGet(void){return &settings;}
int CtAudioExternalActive(const CtAudio* a){return a->active;}
int CtAudioExternalBegin(CtAudio* a,const uint8_t* m,CtAudioExternalEvent e,void* p){
  (void)m;a->active=1;ev=e;ctx=p;return 1;
}
void CtAudioExternalEnd(CtAudio* a){a->active=0;}
int CtAudioExternalHooks(CtAudio* a,CtAudioExternalBefore b,CtAudioExternalAfter f,void* p){
  assert(a->active && p==ctx);before=b;after=f;return 1;
}
static void put16(FILE* f,unsigned v){assert(fputc(v&255,f)!=EOF);assert(fputc((v>>8)&255,f)!=EOF);}
static void put32(FILE* f,unsigned v){put16(f,v);put16(f,v>>16);}
static void wav(const char* path){
  FILE* f=fopen(path,"wb");assert(f);
  assert(fwrite("RIFF",1,4,f)==4);put32(f,42);
  assert(fwrite("WAVEfmt ",1,8,f)==8);put32(f,16);
  put16(f,1);put16(f,1);put32(f,32040);put32(f,64080);put16(f,2);put16(f,16);
  assert(fwrite("data",1,4,f)==4);put32(f,6);
  put16(f,1000);put16(f,2000);put16(f,3000);assert(!fclose(f));
}
static void wav_long(const char* path,int sample){
  FILE* f=fopen(path,"wb");assert(f);
  assert(fwrite("RIFF",1,4,f)==4);put32(f,36+640*2);
  assert(fwrite("WAVEfmt ",1,8,f)==8);put32(f,16);
  put16(f,1);put16(f,1);put32(f,32040);put32(f,64080);put16(f,2);put16(f,16);
  assert(fwrite("data",1,4,f)==4);put32(f,640*2);
  for(int i=0;i<640;i++)put16(f,(unsigned)sample);
  assert(!fclose(f));
}
static void wav_n(const char* path,int n,int sample){
  FILE* f=fopen(path,"wb");assert(f);
  assert(fwrite("RIFF",1,4,f)==4);put32(f,36+(unsigned)n*2);
  assert(fwrite("WAVEfmt ",1,8,f)==8);put32(f,16);
  put16(f,1);put16(f,1);put32(f,32040);put32(f,64080);put16(f,2);put16(f,16);
  assert(fwrite("data",1,4,f)==4);put32(f,(unsigned)n*2);
  for(int i=0;i<n;i++)put16(f,(unsigned)sample);
  assert(!fclose(f));
}
static uint8_t ram[65536];
static int frame(int original,unsigned expectedMusic,unsigned expectedDrop){
  uint8_t m=0,d=0;int16_t lr[2]={(int16_t)original,(int16_t)original};
  before(ctx,ram,&m,&d);assert(m==expectedMusic&&d==expectedDrop);
  after(ctx,ram,lr);return lr[0];
}
int main(void){
  char root[]="/tmp/trs-audio-XXXXXX";assert(mkdtemp(root));
  char dir[256],audio[256],map[256],music[256],fx[256],longMusic[256],longMusic2[256];
  snprintf(dir,sizeof dir,"%s/demo",root);snprintf(audio,sizeof audio,"%s/demo/audio",root);
  snprintf(map,sizeof map,"%s/demo/audio/mapa.txt",root);
  snprintf(music,sizeof music,"%s/demo/audio/01.wav",root);snprintf(fx,sizeof fx,"%s/demo/audio/campo_02.wav",root);
  assert(!mkdir(dir,0700));assert(!mkdir(audio,0700));
  snprintf(longMusic,sizeof longMusic,"%s/demo/audio/04.wav",root);
  snprintf(longMusic2,sizeof longMusic2,"%s/demo/audio/05.wav",root);
  wav(music);wav(fx);wav_long(longMusic,1000);wav_long(longMusic2,-1000);
  char tailFx[256],capFx[256];
  snprintf(tailFx,sizeof tailFx,"%s/demo/audio/campo_06.wav",root);snprintf(capFx,sizeof capFx,"%s/demo/audio/campo_08.wav",root);
  wav_n(tailFx,640,500);wav_n(capFx,30000,500);
  FILE* f=fopen(map,"wb");assert(f);assert(fputs("TRSAUDIO/1\nM 01 100 1\nM 04 100 10\nM 05 100 10\nF 02 100\nF 06 100\nF 08 100\n",f)>=0);assert(!fclose(f));
  CtPlayback* p=CtPlaybackLoad(root,"demo=on");assert(p);
  struct CtAudio a={0};settings.musicExternalVolume=settings.effectsExternalVolume=100;
  assert(CtPlaybackAttach(p,&a));
  ram[0x80]=1;ram[0x53]=1;ram[0x4d]=ram[0xf161]=255;
  assert(frame(0,1,0)==1000);assert(frame(0,1,0)==2000);assert(frame(0,1,0)==3000);
  settings.musicExternalVolume=50;assert(frame(0,1,0)==1000);
  settings.musicExternalVolume=0;assert(frame(0,1,0)==0);
  settings.musicExternalVolume=100;assert(frame(0,1,0)==2000);
  ram[0x80]=4;
  for(int i=0;i<320;i++)assert(frame(0,1,0)==1000*i/320);
  for(int i=320;i<660;i++)assert(frame(0,1,0)==1000);
  ram[0x53]=0;assert(frame(123,0,0)==123);
  ram[0x53]=1;
  for(int i=0;i<320;i++)assert(frame(0,1,0)==1000*i/320);
  assert(frame(0,1,0)==1000);
  ram[0x80]=5;
  for(int i=0;i<320;i++)assert(frame(0,1,0)==1000*(320-i)/320-1000*i/320);
  assert(frame(0,1,0)==-1000);
  ram[0x80]=4;assert(frame(0,1,0)==-1000);
  // Switch to missing track during crossfade: original only, no tail.
  ram[0x80]=3;assert(frame(123,0,0)==123);
  ram[0x86]=0xc0;ram[0xf163]=255;
  ev(ctx,0,2,128,0,0);assert(CtPlaybackEffectsBusy(p,ram));
  assert(frame(0,0,0xc0)==992);
  settings.effectsExternalVolume=0;assert(frame(0,0,0xc0)==0);
  settings.effectsExternalVolume=100;assert(frame(0,0,0xc0)==2976);
  assert(!CtPlaybackEffectsBusy(p,ram));assert(frame(123,0,0)==123);
  // The tail: once the driver lets the pair go, the file keeps ringing over the chip (not silenced), at the last
  // fade the driver gave it, without holding the game (not busy), until a new effect on the pair stops it.
  ram[0x86]=0xc0;ram[0xf163]=255;ev(ctx,0,6,128,0,0);
  assert(frame(0,0,0xc0)==496);
  ram[0x86]=0;assert(!CtPlaybackEffectsBusy(p,ram));
  assert(frame(123,0,0)==123+496);
  ram[0xf163]=0;assert(frame(123,0,0)==123+496);ram[0xf163]=255;
  ev(ctx,0,7,128,0,0);assert(frame(123,0,0)==123);
  // A held effect at fade 0 is silent, and its tail stays silent (the latched fade).
  ram[0x86]=0xc0;ram[0xf163]=0;ev(ctx,0,6,128,0,0);assert(frame(0,0,0xc0)==0);
  ram[0x86]=0;assert(frame(0,0,0)==0);ram[0xf163]=255;
  // The tail is capped at 0.75 s (24030 samples) after the release; the file runs to its end while held.
  ram[0x86]=0xc0;ev(ctx,0,8,128,0,0);assert(frame(0,0,0xc0)==496);
  ram[0x86]=0;
  { int n=0; while(frame(0,0,0)==496 && n<30000) n++; assert(n==24030); }
  assert(frame(77,0,0)==77);
  CtAudioExternalEnd(&a);CtPlaybackFree(p);
  assert(!CtPlaybackLoad(root,"demo=on,other=on"));
  assert(!unlink(fx));assert(!CtPlaybackLoad(root,"demo=on"));
  assert(!unlink(tailFx));assert(!unlink(capFx));
  assert(!unlink(map));assert(!unlink(music));assert(!unlink(longMusic));assert(!unlink(longMusic2));assert(!rmdir(audio));assert(!rmdir(dir));assert(!rmdir(root));
  puts("TE AUDIO PLAYBACK PASS");return 0;
}
