#ifndef CT_TE_RUNTIME_IDENTITY_H
#define CT_TE_RUNTIME_IDENTITY_H
/* Linux diagnostic identity. Hash the actual running executable, not a path
 * supplied by a save or launcher. SDL version/driver and selected effective
 * host values are included; shared-library bytes and external resources are
 * not yet covered. No compatibility attestation is made by these helpers. */
#include "ct_te_state_store.h"
#include "SDL.h"
#if defined(__linux__) && !defined(__ANDROID__)
#define CT_TE_EXE_LIMIT (64u*1024u*1024u)
static inline int CtTeRunningExeDigest(uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  int fd=open("/proc/self/exe",O_RDONLY|O_CLOEXEC);if(fd<0)return 0;
  struct stat st,after;int ok=0;uint8_t* bytes=NULL;
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size<=0||st.st_size>CT_TE_EXE_LIMIT)goto done;
  size_t n=(size_t)st.st_size,off=0;bytes=malloc(n);if(!bytes)goto done;
  while(off<n){ssize_t got=read(fd,bytes+off,n-off);if(got<0&&errno==EINTR)continue;if(got<=0)goto done;off+=(size_t)got;}
  uint8_t extra;ssize_t tail;do{tail=read(fd,&extra,1);}while(tail<0&&errno==EINTR);
  if(tail!=0||fstat(fd,&after)||after.st_size!=st.st_size||after.st_mtim.tv_sec!=st.st_mtim.tv_sec||after.st_mtim.tv_nsec!=st.st_mtim.tv_nsec||after.st_ctim.tv_sec!=st.st_ctim.tv_sec||after.st_ctim.tv_nsec!=st.st_ctim.tv_nsec)goto done;
  CtTeSha256(bytes,n,out);ok=1;
done:free(bytes);close(fd);return ok;
}
typedef struct {
  int interactive, no_pace, embedded, rule_audio, sync_free, sound_instant;
  int audio_hz, samples_per_frame, ui_opacity, ui_abalone;
} CtTeRuntimeValues;
static inline int CtTeRuntimeDigest(const CtTeRuntimeValues* r,uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);if(!r||r->audio_hz<0||r->samples_per_frame<0||r->ui_opacity<0||r->ui_opacity>100)return 0;
  int values[]={r->interactive,r->no_pace,r->embedded,r->rule_audio,r->sync_free,r->sound_instant,r->audio_hz,r->samples_per_frame,r->ui_opacity,r->ui_abalone};
  for(int i=0;i<10;i++)if((i<6||i==9)&&(values[i]<0||values[i]>1))return 0;
  SDL_version v;SDL_GetVersion(&v);const char* drivers[]={SDL_GetCurrentVideoDriver(),SDL_GetCurrentAudioDriver()};
  uint8_t b[256];size_t pos=0;memcpy(b,"TRSRUN01",8);pos=8;
#define PUT(v) do{CtTeStatePut32(b+pos,(uint32_t)(v));pos+=4;}while(0)
  PUT(v.major);PUT(v.minor);PUT(v.patch);PUT(SDL_BYTEORDER);PUT(sizeof(void*));PUT(sizeof(int));PUT(sizeof(double));
  for(int i=0;i<10;i++)PUT(values[i]);
  for(int i=0;i<2;i++){size_t n=drivers[i]?strlen(drivers[i]):0;if(n>63)return 0;PUT(n);if(n){memcpy(b+pos,drivers[i],n);pos+=n;}}
#undef PUT
  CtTeSha256(b,pos,out);return 1;
}
#endif
#endif
