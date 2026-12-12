#ifndef CT_TE_SNAPSHOT_H
#define CT_TE_SNAPSHOT_H
/* DEV05.7: strict component directory for an eventual full native snapshot.
 * Not a capability flag: a complete directory is necessary, not sufficient
 * for exact resume. The native host must validate all codecs before commit.
 * No game data shipped; payloads are local to the player. Linux only for now. */
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_SNAPSHOT_COUNT 9u
#define CT_TE_SNAPSHOT_META (16u + 12u*CT_TE_SNAPSHOT_COUNT)
enum { CTSS_HOST=1, CTSS_WRAM, CTSS_SCENE, CTSS_WORLD, CTSS_BATTLE,
       CTSS_VIDEO, CTSS_AUDIO, CTSS_INPUT, CTSS_EXTENSIONS };
typedef struct { uint32_t version; const uint8_t* data; size_t len; } CtTeSnapshotPart;
/* Ordered, unique, nonempty, versioned. Inactive modes need explicit versioned
 * records, not omission. Outer TRSSTATE envelope binds full build/resources. */
static inline int CtTeSnapshotPack(const CtTeSnapshotPart parts[CT_TE_SNAPSHOT_COUNT],uint8_t** out,size_t* len){
  if(!out||!len)return 0; *out=NULL;*len=0;if(!parts)return 0;
  size_t n=CT_TE_SNAPSHOT_META;
  for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){
    if(!parts[i].version||!parts[i].data||!parts[i].len||parts[i].len>CT_TE_STATE_MAX-n)return 0;
    n+=parts[i].len;
  }
  uint8_t* b=malloc(n);if(!b)return 0;
  memcpy(b,"TRSCOMP1",8);CtTeStatePut32(b+8,1);CtTeStatePut32(b+12,CT_TE_SNAPSHOT_COUNT);
  size_t off=CT_TE_SNAPSHOT_META;
  for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){
    uint8_t* h=b+16+12*i;CtTeStatePut32(h,i+1);CtTeStatePut32(h+4,parts[i].version);CtTeStatePut32(h+8,(uint32_t)parts[i].len);
    memcpy(b+off,parts[i].data,parts[i].len);off+=parts[i].len;
  }
  *out=b;*len=n;return 1;
}
/* No output changes on failure. Exact versions supplied by the running build. */
static inline int CtTeSnapshotParse(const uint8_t* b,size_t n,const uint32_t versions[CT_TE_SNAPSHOT_COUNT],CtTeSnapshotPart out[CT_TE_SNAPSHOT_COUNT]){
  if(!b||!versions||!out||n<CT_TE_SNAPSHOT_META||n>CT_TE_STATE_MAX||memcmp(b,"TRSCOMP1",8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=CT_TE_SNAPSHOT_COUNT)return 0;
  CtTeSnapshotPart tmp[CT_TE_SNAPSHOT_COUNT];size_t off=CT_TE_SNAPSHOT_META;
  for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){
    const uint8_t* h=b+16+12*i;uint32_t v=CtTeStateU32(h+4),l=CtTeStateU32(h+8);
    if(CtTeStateU32(h)!=i+1||!v||v!=versions[i]||!l||l>n-off)return 0;
    tmp[i]=(CtTeSnapshotPart){v,b+off,l};off+=l;
  }
  if(off!=n)return 0;
  memcpy(out,tmp,sizeof tmp);return 1;
}
/* All validations operate on staged state, before touching the live engine.
 * The caller owns staging and must discard it on error; callbacks must never
 * mutate live objects. No generic commit: the host owns the final swap. */
typedef int (*CtTeSnapshotStageFn)(void*,const CtTeSnapshotPart*);
static inline int CtTeSnapshotStage(const CtTeSnapshotPart parts[CT_TE_SNAPSHOT_COUNT],const CtTeSnapshotStageFn stage[CT_TE_SNAPSHOT_COUNT],void* staging){
  if(!parts||!stage||!staging)return 0;
  for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++)if(!stage[i]||!parts[i].data||!parts[i].len||!parts[i].version)return 0;
  for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++)if(!stage[i](staging,&parts[i]))return 0;
  return 1;
}
#endif
#endif
