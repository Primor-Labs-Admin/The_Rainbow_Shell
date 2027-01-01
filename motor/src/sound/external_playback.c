/* Optional output-only replacement: original PR54 song/effect IDs, explicit external package.
   No ROM extraction, default content or environment lookup inside this module. */
#include "ct_path_abs.h"
#include "external_playback.h"
#include "external_pcm.h"
#include "trilha.h"
#include "../ct_mod_selection.h"
#include "../settings.h"
#ifdef CT_ARTE_COMPACTA
#include "../dr_mp3.h"
#endif
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "../ct_te_state_store.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define MAX_PCM (64u*1024u*1024u)
/* One row per track: up to every music id (255) and every field and battle effect id (256 + 256). Was 128 until the
   technique sounds (2026-12-12) needed more; a map of up to 128 rows reads and digests exactly as before. */
#define MAX_TRACKS (255u+256u+256u)
/* repeat: an effect that loops (map row "B XX ganho laco" / "F XX ganho laco"): while the driver holds the pair the
   file goes back to `loop` at its end, so it lasts as long as the chip's own repeating sound (flames, wind, water). */
typedef struct Track { CtExternalPcm pcm; unsigned gain; size_t loop; int repeat; } Track;
typedef struct Voice { Track* t; size_t pos; unsigned pan, fade; size_t tail, release; } Voice;
/* An effect file may ring past the original sound: once the driver lets the pair go ($86), the file keeps playing
   (at the last fade the driver gave it) for up to TAIL_MAX samples, without silencing the music that takes the
   voices back. A new effect on the pair, or the driver's stop (id FF), ends it. */
#define TAIL_MAX (32040u*3u/4u)
/* A repeating effect never rings past the original: when the driver lets go it fades out over LOOP_FADE; when a new
   effect or the stop takes the pair it fades out over CUT_FADE (instead of a click), beside the new effect. */
#define LOOP_FADE (32040u*3u/20u)
#define CUT_FADE (32040u*3u/100u)
struct CtPlayback {
  Track music[255], effects[2][256]; Voice fx[2], cut[2]; int song; size_t pos, age;
  Track* outgoing; size_t outgoingPos; int musicPlaying; CtTrilha* trilha;
};
static int regular(const char* p,size_t max) {
  struct stat s; return !lstat(p,&s) && S_ISREG(s.st_mode) && s.st_size>0 && (uint64_t)s.st_size<=max;
}
static int directory(const char* p) {
  struct stat s;return !lstat(p,&s)&&S_ISDIR(s.st_mode);
}
static int number(const char* s,unsigned max,unsigned* out) {
  if(!*s)return 0;
  unsigned v=0;
  for(;*s;s++){if(*s<'0'||*s>'9'||v>max/10)return 0;v=v*10+(unsigned)(*s-'0');if(v>max)return 0;}
  *out=v;return 1;
}
static int hexid(const char* s,unsigned* out) {
  if(strlen(s)!=2)return 0;
  unsigned v=0;for(int i=0;i<2;i++){char c=s[i];int n=c>='0'&&c<='9'?c-'0':c>='A'&&c<='F'?c-'A'+10:-1;if(n<0)return 0;v=v*16+(unsigned)n;}
  *out=v;return 1;
}
#ifdef CT_ARTE_COMPACTA
/* The same sound as MP3 (X.mp3 where X.wav is not there): its samples are the WAV's, one for one, at the chip's 32040 Hz
   (MP3 has no such rate: the file says 32000 and only the label differs). tools/compacta_pacote.py makes them. */
static int mp3Pcm(const uint8_t* b,size_t n,CtExternalPcm* out) {
  drmp3_config c;drmp3_uint64 fr=0;int16_t* in=drmp3_open_memory_and_read_pcm_frames_s16(b,n,&c,&fr,NULL);
  if(!in)return 0;
  if(c.sampleRate!=32000||c.channels<1||c.channels>2||!fr||fr>32040u*300u){free(in);return 0;}
  if(c.channels==1){int16_t* s=malloc((size_t)fr*4);if(s)for(size_t i=0;i<(size_t)fr;i++)s[2*i]=s[2*i+1]=in[i];free(in);if(!s)return 0;in=s;}
  out->samples=in;out->frames=(size_t)fr;return 1;
}
#endif
static int loadTrack(Track* t,const char* path,size_t* used) {
  int mp3=0;(void)mp3;
#ifdef CT_ARTE_COMPACTA
  char alt[1100];const size_t pl=strlen(path);FILE* w=fopen(path,"rb");
  if(w)fclose(w);else if(pl>4&&pl<sizeof alt){memcpy(alt,path,pl-3);strcpy(alt+pl-3,"mp3");path=alt;mp3=1;}
#endif
  if(!regular(path,32u*1024u*1024u))return 0;
  FILE* f=fopen(path,"rb");if(!f)return 0;
  if(fseek(f,0,SEEK_END)){fclose(f);return 0;}
  long n=ftell(f);if(n<44||n>32L*1024*1024||fseek(f,0,SEEK_SET)){fclose(f);return 0;}
  uint8_t* b=malloc((size_t)n);if(!b){fclose(f);return 0;}
  int ok=fread(b,1,(size_t)n,f)==(size_t)n;fclose(f);
#ifdef CT_ARTE_COMPACTA
  if(ok&&mp3)ok=mp3Pcm(b,(size_t)n,&t->pcm);else
#endif
  if(ok)ok=CtExternalPcmWav(b,(size_t)n,&t->pcm);
  free(b);
  if(!ok)return 0;
  size_t bytes=t->pcm.frames*4;
  if(bytes>MAX_PCM-*used){CtExternalPcmFree(&t->pcm);return 0;}
  *used+=bytes;return 1;
}
void CtPlaybackFree(CtPlayback* p){
  if(!p)return;
  for(int i=0;i<255;i++)CtExternalPcmFree(&p->music[i].pcm);
  for(int j=0;j<2;j++)for(int i=0;i<256;i++)CtExternalPcmFree(&p->effects[j][i].pcm);
  CtTrilhaFree(p->trilha);free(p);
}
CtPlayback* CtPlaybackLoad(const char* root,const char* sel){
  if(!sel||!*sel)return NULL;
  if(!root||!CT_PATH_IS_ABS(root)||strlen(root)>800||!CtModSelectionValid(sel)||strchr(sel,','))return NULL;
  const char* eq=strchr(sel,'=');if(!eq)return NULL;
  char dir[1024],path[1100];int n=snprintf(dir,sizeof dir,"%s/%.*s",root,(int)(eq-sel),sel);
  if(n<0||n>=(int)sizeof dir||!directory(root)||!directory(dir))return NULL;
  snprintf(path,sizeof path,"%s/audio",dir);if(!directory(path))return NULL;
  snprintf(path,sizeof path,"%s/audio/mapa.txt",dir);if(!regular(path,16384))return NULL;
  FILE* f=fopen(path,"rb");if(!f)return NULL;
  CtPlayback* p=calloc(1,sizeof *p);if(!p){fclose(f);return NULL;}p->song=-1;
  char line[160];unsigned count=0;size_t used=0;int ok=1;
  if(!fgets(line,sizeof line,f)||strcmp(line,"TRSAUDIO/1\n"))ok=0;
  while(ok&&fgets(line,sizeof line,f)){
    if(!strchr(line,'\n')){ok=0;break;}
    char kind[4],id[8],gain[16],loop[16],extra[2];unsigned i,g,l=0;
    int fields=sscanf(line,"%3s %7s %15s %15s %1s",kind,id,gain,loop,extra);
    if(fields!=3&&fields!=4){ok=0;break;}
    if(!hexid(id,&i)||!number(gain,200,&g)||++count>MAX_TRACKS){ok=0;break;}
    Track* t=NULL;
    if(!strcmp(kind,"M")&&fields==4&&i<255&&number(loop,32040u*300u,&l)){
      t=&p->music[i];snprintf(path,sizeof path,"%s/audio/%02X.wav",dir,i);
    }else if((!strcmp(kind,"F")||!strcmp(kind,"B"))&&(fields==3||(fields==4&&number(loop,32040u*300u,&l)))){
      int b=kind[0]=='B';t=&p->effects[b][i];snprintf(path,sizeof path,"%s/audio/%s_%02X.wav",dir,b?"batalha":"campo",i);
    }
    if(!t||t->pcm.samples||!loadTrack(t,path,&used)||l>=t->pcm.frames){ok=0;break;}
    t->gain=g;t->loop=l;t->repeat=kind[0]!='M'&&fields==4;
  }
  if(ferror(f))ok=0;
  fclose(f);
  if(!ok||!count){CtPlaybackFree(p);fprintf(stderr,"[audio mod] invalid profile; original audio\n");return NULL;}
  return p;
}
int CtPlaybackTrilha(CtPlayback** p,const char* root,const char* sel){
  if(!p||!sel||!*sel||!root||!CT_PATH_IS_ABS(root)||strlen(root)>800||!CtModSelectionValid(sel)||strchr(sel,','))return 0;
  const char* eq=strchr(sel,'=');if(!eq)return 0;
  char dir[1024];int n=snprintf(dir,sizeof dir,"%s/%.*s",root,(int)(eq-sel),sel);
  if(n<0||n>=(int)sizeof dir-16||!directory(root)||!directory(dir))return 0;
  strcat(dir,"/orquestra");if(!directory(dir))return 0;
  int outro=0;CtTrilha* t=CtTrilhaLoad(dir,&outro);if(!t)return 0;
  if(!*p){*p=calloc(1,sizeof **p);if(!*p){CtTrilhaFree(t);return 0;}(*p)->song=-1;}
  CtTrilhaFree((*p)->trilha);(*p)->trilha=t;return 1;
}
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Canonical identity of the accepted, decoded stereo PCM and effective
 * per-track settings, not paths, WAV metadata, playback position or history.
 * NULL is explicitly the empty accepted set. No file is reopened. */
int CtPlaybackEffectiveDigest(const CtPlayback* p,uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  uint8_t* manifest=calloc(1,12+MAX_TRACKS*52);if(!manifest)return 0;memcpy(manifest,"TRSPCM01",8);unsigned count=0;size_t used=0;
  if(p)for(unsigned kind=0;kind<3;kind++)for(unsigned id=0;id<(kind==0?255u:256u);id++){
    const Track* t=kind==0?&p->music[id]:&p->effects[kind-1][id];
    if(!t->pcm.samples){if(t->pcm.frames){free(manifest);return 0;}continue;}
    if(count>=MAX_TRACKS||!t->pcm.frames||t->pcm.frames>(MAX_PCM-used)/4||t->gain>200||t->loop>=t->pcm.frames){free(manifest);return 0;}
    size_t bytes=t->pcm.frames*4;used+=bytes;
    uint8_t* e=manifest+12+52*count++;CtTeStatePut32(e,kind);CtTeStatePut32(e+4,id);
    CtTeStatePut32(e+8,t->gain);CtTeStatePut32(e+12,(uint32_t)t->loop|(t->repeat?0x80000000u:0u));CtTeStatePut32(e+16,(uint32_t)t->pcm.frames);   // bit 31 of the loop: an effect that repeats (no older map has one)
    const uint16_t endian=1;
    if(*(const uint8_t*)&endian)CtTeSha256((const uint8_t*)t->pcm.samples,bytes,e+20);
    else {uint8_t* le=malloc(bytes);if(!le){free(manifest);return 0;}
      for(size_t i=0;i<bytes/2;i++){uint16_t v=(uint16_t)t->pcm.samples[i];le[2*i]=(uint8_t)v;le[2*i+1]=(uint8_t)(v>>8);}
      CtTeSha256(le,bytes,e+20);free(le);}
  }
  if(p&&!count){free(manifest);return p->trilha!=NULL;}   // só a trilha: como sem pacote (ela nunca entrou no resumo)
  CtTeStatePut32(manifest+8,count);CtTeSha256(manifest,12+52*count,out);free(manifest);return 1;
}
#endif
/* "Aprimoramento de FX" (the launcher's Som page, with the game paused). Without a host's word the effects play, as they always did. */
static int g_fx=1,g_fxTem=0;
int CtPlaybackFx(int set){
  if(set==-2)g_fxTem=0;else if(set>=0){g_fxTem=1;g_fx=set!=0;}
  return g_fxTem?g_fx:-1;
}
int CtPlaybackEfeitos(CtPlayback** p,const char* root,const char* sel){
  if(!p)return 0;
  if(*p)for(int j=0;j<2;j++)for(int i=0;i<256;i++)if((*p)->effects[j][i].pcm.samples)return 1;
  CtPlayback* q=CtPlaybackLoad(root,sel);if(!q)return 0;
  if(!*p){*p=q;return 1;}
  memcpy((*p)->effects,q->effects,sizeof q->effects);memset(q->effects,0,sizeof q->effects);   // the samples change hands
  CtPlaybackFree(q);return 1;
}
static void event(void* ctx,int pair,unsigned id,uint8_t pan,int set,uint64_t sample){
  (void)sample;CtPlayback* p=ctx;if(pair<0||pair>1)return;
  Voice* v=&p->fx[pair];
  if(v->t&&v->t->repeat){p->cut[pair]=*v;p->cut[pair].release=CUT_FADE;}
  v->t=NULL;v->pos=0;v->pan=pan;v->fade=255;v->tail=0;
  if(g_fx&&set>=0&&set<2&&id<256&&p->effects[set][id].pcm.samples)v->t=&p->effects[set][id];
}
static void before(void* ctx,const uint8_t* ram,uint8_t* music,uint8_t* drop){
  CtPlayback* p=ctx;int song=ram[0x80];
  if(song!=p->song){
    p->outgoing=NULL;
    // Crossfade only between two actually playing, full-length external tracks.
    // Missing tracks continue to use the original SPC without residual PCM.
    if(p->musicPlaying&&p->age>=320&&p->song>=0&&p->song<255&&song<255&&ram[0x53]&&
       p->music[p->song].pcm.frames>=640&&p->music[song].pcm.frames>=640){
      p->outgoing=&p->music[p->song];p->outgoingPos=p->pos;
    }
    p->song=song;p->pos=0;p->age=0;
  }
  *music=(song<255&&ram[0x53]&&p->music[song].pcm.samples)!=0;
  // The driver may stop and later resume the same song ID. Preserve the
  // loop cursor but ramp back in instead of jumping from silence to full PCM.
  if(*music&&!p->musicPlaying)p->age=0;
  p->musicPlaying=*music;
  if(!*music)p->outgoing=NULL;
  if(p->trilha&&CtTrilhaAntes(p->trilha,ram))*music=1;
  *drop=0;
  // Switched off in the middle of an effect: a short fade, and the chip has its voices back at once.
  if(!g_fx)for(int j=0;j<2;j++)if(p->fx[j].t){
    if(p->fx[j].pos<p->fx[j].t->pcm.frames){p->cut[j]=p->fx[j];p->cut[j].release=CUT_FADE;}
    p->fx[j].t=NULL;
  }
  // Silence the chip's pair only while the driver holds it: in the tail the music may take the voices back.
  for(int j=0;j<2;j++){Voice* v=&p->fx[j];unsigned mask=j?0x30:0xc0;
    if(v->t&&v->pos<v->t->pcm.frames&&(ram[0x86]&mask))*drop|=(uint8_t)mask;}
}
static int16_t clip(int x){return x>32767?32767:x< -32768?-32768:(int16_t)x;}
static void after(void* ctx,const uint8_t* ram,int16_t* lr){
  CtPlayback* p=ctx;int sum[2]={lr[0],lr[1]};
  if(p->song>=0&&p->song<255&&ram[0x53]){
    Track* t=&p->music[p->song];
    if(t->pcm.samples){
      if(p->pos>=t->pcm.frames)p->pos=t->loop;
      // Short onset ramp on real-length external tracks; do not restart on loop.
      // Keep driver fades and original SPC fallback untouched.
      unsigned onset=(t->pcm.frames>=640 && p->age<320)?(unsigned)p->age:320;
      for(int c=0;c<2;c++)sum[c]+=(int)((int64_t)t->pcm.samples[p->pos*2+c]*t->gain*CtSettingsGet()->musicExternalVolume*ram[0x4d]*ram[0xf161]*onset/(10000LL*255*255*320));
      if(p->outgoing&&p->age<320){
        Track* old=p->outgoing;
        if(p->outgoingPos>=old->pcm.frames)p->outgoingPos=old->loop;
        for(int c=0;c<2;c++)sum[c]+=(int)((int64_t)old->pcm.samples[p->outgoingPos*2+c]*old->gain*CtSettingsGet()->musicExternalVolume*ram[0x4d]*ram[0xf161]*(int64_t)(320-p->age)/(10000LL*255*255*320));
        p->outgoingPos++;
      }
      if(p->age<320)p->age++;
      if(p->age>=320)p->outgoing=NULL;
      p->pos++;
    }
  }
  if(p->trilha)CtTrilhaDepois(p->trilha,ram,CtSettingsGet()->musicExternalVolume,sum);
  for(int j=0;j<2;j++){
    Voice* v=&p->fx[j];unsigned mask=j?0x30:0xc0;
    if(!v->t||v->pos>=v->t->pcm.frames)continue;
    if(ram[0x86]&mask){v->fade=ram[j?0xf165:0xf163];v->tail=0;}
    else if(++v->tail>(v->t->repeat?LOOP_FADE:TAIL_MAX)){v->t=NULL;continue;}
    unsigned pan[2]={255-v->pan,v->pan};unsigned fade=v->fade;
    // A repeating effect the driver let go: linear fade over LOOP_FADE (the others keep their tail as before).
    int64_t out=v->t->repeat&&v->tail?(int64_t)(LOOP_FADE-v->tail):1,den=v->t->repeat&&v->tail?LOOP_FADE:1;
    for(int c=0;c<2;c++)sum[c]+=(int)((int64_t)v->t->pcm.samples[v->pos*2+c]*v->t->gain*CtSettingsGet()->effectsExternalVolume*(pan[c]>128?128:pan[c])*fade*out/(10000LL*128*255*den));
    if(++v->pos>=v->t->pcm.frames&&v->t->repeat)v->pos=v->t->loop;
  }
  for(int j=0;j<2;j++){
    Voice* v=&p->cut[j];
    if(!v->t||!v->release){v->t=NULL;continue;}
    unsigned pan[2]={255-v->pan,v->pan};unsigned fade=v->fade;
    for(int c=0;c<2;c++)sum[c]+=(int)((int64_t)v->t->pcm.samples[v->pos*2+c]*v->t->gain*CtSettingsGet()->effectsExternalVolume*(pan[c]>128?128:pan[c])*fade*(int64_t)v->release/(10000LL*128*255*CUT_FADE));
    v->release--;
    if(++v->pos>=v->t->pcm.frames){if(v->t->repeat)v->pos=v->t->loop;else v->t=NULL;}
  }
  lr[0]=clip(sum[0]);lr[1]=clip(sum[1]);
}
int CtPlaybackAttach(CtPlayback* p,CtAudio* a){
  if(!p||!a)return 0;
  if(CtAudioExternalActive(a))return 1;
  p->song=-1;p->pos=0;p->age=0;p->outgoing=NULL;p->musicPlaying=0;memset(p->fx,0,sizeof p->fx);memset(p->cut,0,sizeof p->cut);
  CtTrilhaZera(p->trilha);
  if(!CtAudioExternalBegin(a,NULL,event,p))return 0;
  if(!CtAudioExternalHooks(a,before,after,p)){CtAudioExternalEnd(a);return 0;}
  return 1;
}

int CtPlaybackEffectsBusy(const CtPlayback* p,const uint8_t* ram){
  if(!p||!ram)return 0;
  for(int j=0;j<2;j++){
    const Voice* v=&p->fx[j];unsigned mask=j?0x30:0xc0;
    if(v->t&&v->pos<v->t->pcm.frames&&(ram[0x86]&mask))return 1;
  }
  return 0;
}
