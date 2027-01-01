/* Aprimoramento de FX: ligar e desligar os efeitos do pacote durante a partida (CtPlaybackFx) e acrescentá-los a uma sessão
   que começou sem eles (CtPlaybackEfeitos). Fixtures sintéticas, sem ROM.
   cc -std=gnu11 -O2 -Isrc -Isrc/sound tests/ct_audio_fx_test.c src/sound/{external_playback,external_pcm,trilha}.c -lm -o t; ./t "$(mktemp -d)" */
#include "../src/sound/external_playback.h"
#include "../src/settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
static CtAudioExternalBefore pre;
static CtAudioExternalAfter post;
static CtAudioExternalEvent ev;
static void* ctx;
int CtAudioExternalActive(const CtAudio* a){(void)a;return 0;}
int CtAudioExternalBegin(CtAudio* a,const uint8_t* m,CtAudioExternalEvent e,void* c){(void)a;(void)m;ev=e;ctx=c;return 1;}
int CtAudioExternalHooks(CtAudio* a,CtAudioExternalBefore b,CtAudioExternalAfter f,void* c){(void)a;pre=b;post=f;ctx=c;return 1;}
void CtAudioExternalEnd(CtAudio* a){(void)a;}
CtSettings* CtSettingsGet(void){static CtSettings s;s.musicExternalVolume=s.effectsExternalVolume=100;return &s;}
static int pass,fail;
static void check(int ok,const char* what){printf("%s %s\n",ok?"PASSOU":"FALHOU",what);if(ok)pass++;else fail++;}
static char root[600];
static void wav(const char* dir,const char* name,const int16_t* v,int n){
  char p[800];snprintf(p,sizeof p,"%s/%s",dir,name);FILE* f=fopen(p,"wb");if(!f)exit(2);
  uint32_t data=(uint32_t)n*2,riff=36+data;uint16_t one=1,bits=16,align=2;uint32_t rate=32040,bps=64080,fmt=16;
  fwrite("RIFF",1,4,f);fwrite(&riff,4,1,f);fwrite("WAVEfmt ",1,8,f);fwrite(&fmt,4,1,f);fwrite(&one,2,1,f);fwrite(&one,2,1,f);
  fwrite(&rate,4,1,f);fwrite(&bps,4,1,f);fwrite(&align,2,1,f);fwrite(&bits,2,1,f);fwrite("data",1,4,f);fwrite(&data,4,1,f);
  fwrite(v,2,(size_t)n,f);fclose(f);
}
static void mod(const char* id,const char* rows){
  char d[800];snprintf(d,sizeof d,"%s/%s",root,id);mkdir(d,0755);strcat(d,"/audio");mkdir(d,0755);
  static const int16_t v[6]={100,200,300,400,500,600};
  wav(d,"batalha_05.wav",v,6);wav(d,"batalha_06.wav",v,6);
  char p[900];snprintf(p,sizeof p,"%s/mapa.txt",d);FILE* f=fopen(p,"w");if(!f)exit(2);fprintf(f,"TRSAUDIO/1\n%s",rows);fclose(f);
}
static uint8_t r[65536];
static int one(void){int16_t lr[2]={0,0};post(ctx,r,lr);return lr[1];}   /* canal direito: pan 128 = ganho cheio */
int main(int argc,char** argv){
  if(argc!=2||strlen(argv[1])>500)return 2;
  snprintf(root,sizeof root,"%s",argv[1]);
  mod("fx","B 05 100 2\nB 06 100\n");
  uint8_t m=0,d=0;r[0xf163]=255;r[0x86]=0xc0;
  check(CtPlaybackFx(-1)==-1,"sem pacote, não há o que ligar");
  CtPlayback* p=NULL;
  check(!CtPlaybackEfeitos(&p,root,"nada=on")&&!p,"pacote ausente não cria nada");
  check(CtPlaybackEfeitos(&p,root,"fx=on")&&p,"sessão sem pacote passa a ter os efeitos");if(!p)return 1;
  CtPlayback* antes=p;check(CtPlaybackEfeitos(&p,root,"fx=on")&&p==antes,"pedir de novo não troca nem relê");
  CtPlaybackAttach(p,(CtAudio*)p);
  CtPlaybackFx(0);check(CtPlaybackFx(-1)==0,"começa desligado");
  ev(ctx,0,5,128,1,0);pre(ctx,r,&m,&d);check(d==0&&one()==0,"desligado: o chip toca, o pacote cala");
  CtPlaybackFx(1);pre(ctx,r,&m,&d);check(d==0&&one()==0,"ligado no meio: o som do chip em curso termina");
  ev(ctx,0,5,128,1,0);pre(ctx,r,&m,&d);check(d==0xc0&&one()==100,"o próximo efeito já é o do pacote");
  CtPlaybackFx(0);pre(ctx,r,&m,&d);check(d==0,"desligado no meio: o chip volta no mesmo instante");
  int n=0;while(n<10000&&one())n++;check(n>800&&n<=32040*3/100+2,"e o do pacote some em ~30 ms");
  CtPlaybackFx(1);ev(ctx,0,6,128,1,0);one();CtPlaybackFx(0);pre(ctx,r,&m,&d);n=0;while(n<100&&one())n++;
  check(n==5,"efeito curto desligado no meio não recomeça");
  CtPlaybackFree(p);printf("%d passaram, %d falharam\n",pass,fail);return fail!=0;
}
