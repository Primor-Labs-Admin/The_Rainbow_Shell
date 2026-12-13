/* Efeitos que repetem no pacote de áudio (linha "B XX ganho laco"): enquanto o driver segura o par, o arquivo volta a
   `laco` no fim; quando o driver solta, some em LOOP_FADE; quando outro efeito ou a parada toma o par, some em CUT_FADE.
   Sem a coluna `laco`, o efeito toca uma vez só, como antes (controle). Fixtures sintéticas, sem ROM.
   cc -std=gnu11 -Wall -Wextra -Werror -Wno-misleading-indentation -O2 -Imotor/src -Imotor/src/sound \
      motor/tests/ct_audio_lacos_test.c motor/src/sound/external_playback.c motor/src/sound/external_pcm.c -o /tmp/t
   D=$(mktemp -d); /tmp/t "$D" */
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
  mod("laco","B 05 100 2\nB 06 100\n");
  mod("ruim1","B 05 100 6\n");          /* laço fora do arquivo (6 quadros) */
  mod("ruim2","B 05 100 x\n");
  mod("ruim3","B 05 100 2 9\n");
  mod("semlaco","B 05 100\nB 06 100\n");
  check(!CtPlaybackLoad(root,"ruim1=on"),"laço no fim do arquivo é recusado");
  check(!CtPlaybackLoad(root,"ruim2=on"),"laço que não é número é recusado");
  check(!CtPlaybackLoad(root,"ruim3=on"),"linha com coluna a mais é recusada");
  CtPlayback* p=CtPlaybackLoad(root,"laco=on");check(p!=NULL,"mapa com laço aceito");if(!p)return 1;
  CtPlayback* q=CtPlaybackLoad(root,"semlaco=on");check(q!=NULL,"o mesmo mapa sem laço aceito");if(!q)return 1;
  uint8_t dp[32],dq[32];
  check(CtPlaybackEffectiveDigest(p,dp)&&CtPlaybackEffectiveDigest(q,dq)&&memcmp(dp,dq,32),"a identidade do pacote muda com o laço");
  CtPlaybackAttach(p,(CtAudio*)p);
  uint8_t m=0,d=0;r[0xf163]=255;r[0x86]=0xc0;
  ev(ctx,0,5,128,1,0);
  int got[20],want[20]={100,200,300,400,500,600,300,400,500,600,300,400,500,600,300,400,500,600,300,400};
  for(int i=0;i<20;i++)got[i]=one();
  check(!memcmp(got,want,sizeof want),"com o par seguro, toca 100..600 e volta ao quadro 2 (300) sem parar");
  pre(ctx,r,&m,&d);check(d==0xc0,"o chip continua calado enquanto o laço toca");
  check(CtPlaybackEffectsBusy(p,r),"efeito em laço conta como ocupado enquanto o driver segura");
  r[0x86]=0;int a=one(),b=one(),n=2,last=b;
  while(n<10000){int x=one();if(!x&&!one())break;last=x;n++;}
  check(a>=400&&a<=600&&b>0&&n>4000&&n<=32040*3/20+2,"driver soltou: some em ~0,15 s");
  (void)last;pre(ctx,r,&m,&d);check(d==0,"depois de sumir, o chip não é calado");
  r[0x86]=0xc0;ev(ctx,0,5,128,1,0);for(int i=0;i<9;i++)one();
  ev(ctx,0,0xff,0,-1,0);
  int c=one();n=1;while(n<10000&&one())n++;
  check(c>0&&n>800&&n<=32040*3/100+2,"parada no meio: o laço some em ~30 ms em vez de cortar seco");
  pre(ctx,r,&m,&d);check(d==0,"depois da parada o chip não é calado");
  ev(ctx,0,6,128,1,0);int s=0;for(int i=0;i<6;i++)s+=one()!=0;int z=0;for(int i=0;i<20;i++)z+=one()!=0;
  check(s==6&&z==0,"controle: efeito sem laço toca os 6 quadros uma vez só");
  pre(ctx,r,&m,&d);check(d==0,"controle: depois do fim, o chip volta");
  CtPlaybackFree(p);CtPlaybackFree(q);
  printf("PASSOU %d · FALHOU %d\n",pass,fail);return fail!=0;
}
