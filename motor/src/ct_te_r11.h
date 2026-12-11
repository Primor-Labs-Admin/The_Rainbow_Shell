#ifndef CT_TE_R11_H
#define CT_TE_R11_H
#include "ct_voxel_lab.h"
#include "ct_te_experiments.h"
/* Explicit height/material adapter. Heights are authored/validated input,
 * not inferred from tile brightness or priority. No game logic is changed. */
typedef struct { uint8_t height,r,g,b; } CtVoxelTile;
typedef struct { unsigned x,y; uint8_t height,r,g,b; } CtVoxelActor;
static inline size_t CtVoxelBuildMap(const CtVoxelTile* tiles,unsigned w,unsigned h,
    const CtVoxelActor* actors,size_t na,CtVoxelBox* out,size_t cap){
  if(!tiles||!out||!w||!h||w>32||h>32||na>96||(na&&!actors)||cap<(size_t)w*h+na)return 0;
  for(size_t i=0;i<(size_t)w*h;i++)if(!tiles[i].height||tiles[i].height>16)return 0;
  for(size_t i=0;i<na;i++){
    const CtVoxelActor* a=actors+i;
    if(a->x>=w||a->y>=h||!a->height||a->height>16)return 0;
  }
  size_t n=0;
  for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
    const CtVoxelTile* t=tiles+y*w+x;
    out[n++]=(CtVoxelBox){x,y,0,1,1,t->height,t->r,t->g,t->b};
  }
  for(size_t i=0;i<na;i++){
    const CtVoxelActor* a=actors+i;
    out[n++]=(CtVoxelBox){a->x,a->y,tiles[a->y*w+a->x].height,1,1,a->height,a->r,a->g,a->b};
  }
  return n;
}
/* One map-mundo discovery mask per session/current era. Pixel positions from
 * the authoritative world mover (8px cells); group 4 cells per marker.
 * Return 1 only for newly observed cells; no terrain guess or persistence. */
static inline int CtTeObserveWorld(CtTeMap* m,unsigned world,unsigned px,unsigned py,int freeRoam){
  if(!m||freeRoam!=1||world>15||px>=2048||py>=2048)return 0;
  if(m->w!=64||m->h!=64||m->era!=world||m->loc!=0x1f0+world)
    if(!CtTeMapReset(m,world,0x1f0+world,64,64))return 0;
  unsigned x=px/32,y=py/32;
  if(m->seen[y*64+x])return 0;
  return CtTeMapVisit(m,world,0x1f0+world,x,y);
}
/* Original conservative edge-aware 2x experiment, not MMPX or xBR.
 * Preserve flat areas and palette: substitute only when two orthogonal
 * neighbours agree and both opposing neighbours disagree. */
static inline int CtTeEdge2x(const uint8_t* src,uint8_t* dst,unsigned w,unsigned h){
  if(!src||!dst||src==dst||!w||!h||w>1024||h>1024)return 0;
  for(unsigned y=0;y<h;y++)for(unsigned x=0;x<w;x++){
    const uint8_t* p=src+((size_t)y*w+x)*3;
    const uint8_t* u=y?p-w*3:p,*d=y+1<h?p+w*3:p;
    const uint8_t* l=x?p-3:p,*r=x+1<w?p+3:p;
    const uint8_t* a[4]={u,u,d,d},*b[4]={l,r,l,r};
    for(unsigned k=0;k<4;k++){
      const uint8_t* q=p;
      if(!memcmp(a[k],b[k],3)&&memcmp(a[k],a[k^2],3)&&memcmp(b[k],b[k^1],3))q=a[k];
      memcpy(dst+(((size_t)y*2+k/2)*w*2+x*2+k%2)*3,q,3);
    }
  }
  return 1;
}
/* R12: safe size-aware edge filter entry point for future presentation use.
 * Reject overlapping regions, including partial aliases; keep original on failure. */
static inline int CtTeEdge2xChecked(const uint8_t* src,size_t srcCap,uint8_t* dst,size_t dstCap,unsigned w,unsigned h){
  if(!src||!dst||!w||!h||w>1024||h>1024)return 0;
  size_t n=(size_t)w*h*3;
  if(srcCap<n||dstCap<n*4)return 0;
  uintptr_t a=(uintptr_t)src,b=(uintptr_t)dst;
  if((a<=b&&b-a<n)||(b<a&&a-b<n*4))return 0;
  return CtTeEdge2x(src,dst,w,h);
}
/* R12: independent discovery masks for all worlds in a diagnostic session.
 * No save-slot identity is inferred; never persist this session as a save. */
typedef struct { CtTeMap world[16]; } CtTeWorldHistory;
static inline int CtTeObserveHistory(CtTeWorldHistory* history,unsigned world,unsigned px,unsigned py,int freeRoam){
  if(!history||world>15)return 0;
  return CtTeObserveWorld(&history->world[world],world,px,py,freeRoam);
}
/* Export a compact discovery-only view. Unknown cells are always zero.
 * No terrain, destinations or original game content is exposed. */
static inline int CtTeDiscoveryMask(const CtTeWorldHistory* history,unsigned world,uint8_t* out,size_t cap){
  if(!history||world>15||!out||cap<4096)return 0;
  const CtTeMap* m=&history->world[world];
  if(m->w!=64||m->h!=64||m->era!=world||m->loc!=0x1f0+world){
    memset(out,0,4096);return 1;
  }
  for(size_t i=0;i<4096;i++)out[i]=m->seen[i]?1:0;
  return 1;
}
/* R13: deterministic portable discovery snapshot. Caller supplies a verified
 * 32-byte identity of a particular save/profile. No disk writes or auto-binding.
 * Format: TRM1 + identity + 16 packed 64x64 masks + little-endian CRC32.
 * CRC detects accidental damage, not malicious forgery. */
#define CT_TE_HISTORY_BYTES (4+32+16*512+4)
static inline uint32_t CtTeHistoryCRC(const uint8_t* p,size_t n){
  uint32_t c=0xffffffffu;
  for(size_t i=0;i<n;i++){c^=p[i];for(int b=0;b<8;b++)c=(c>>1)^(0xedb88320u& (0u-(c&1u)));}
  return ~c;
}
static inline int CtTeHistoryIdentity(const uint8_t id[32]){
  if(!id)return 0;
  unsigned nonzero=0;for(unsigned i=0;i<32;i++)nonzero|=id[i];return nonzero!=0;
}
static inline int CtTeHistoryEncode(const CtTeWorldHistory* h,const uint8_t id[32],uint8_t* out,size_t n){
  if(!h||!CtTeHistoryIdentity(id)||!out||n!=CT_TE_HISTORY_BYTES)return 0;
  uint8_t staged[CT_TE_HISTORY_BYTES]={0},mask[4096];
  memcpy(staged,"TRM1",4);memcpy(staged+4,id,32);
  for(unsigned w=0;w<16;w++){
    if(!CtTeDiscoveryMask(h,w,mask,sizeof mask))return 0;
    for(unsigned i=0;i<4096;i++)if(mask[i])staged[36+w*512+i/8]|=(uint8_t)(1u<<(i%8));
  }
  uint32_t crc=CtTeHistoryCRC(staged,n-4);
  for(unsigned i=0;i<4;i++)staged[n-4+i]=(uint8_t)(crc>>(8*i));
  memcpy(out,staged,n);return 1;
}
static inline int CtTeHistoryDecode(CtTeWorldHistory* h,const uint8_t id[32],const uint8_t* in,size_t n){
  if(!h||!CtTeHistoryIdentity(id)||!in||n!=CT_TE_HISTORY_BYTES||memcmp(in,"TRM1",4)||memcmp(in+4,id,32))return 0;
  uint32_t crc=CtTeHistoryCRC(in,n-4);
  for(unsigned i=0;i<4;i++)if(in[n-4+i]!=(uint8_t)(crc>>(8*i)))return 0;
  CtTeWorldHistory staged={0};
  for(unsigned w=0;w<16;w++){
    if(!CtTeMapReset(&staged.world[w],w,0x1f0+w,64,64))return 0;
    for(unsigned i=0;i<4096;i++)staged.world[w].seen[i]=(in[36+w*512+i/8]>>(i%8))&1;
  }
  *h=staged;return 1;
}
/* R13: render discovery and current position without terrain data or spoilers.
 * Position is supplied by the caller from the authoritative mover. */
static inline int CtTeMinimapMask(const CtTeWorldHistory* h,unsigned world,unsigned px,unsigned py,uint8_t* out,size_t cap){
  if(!h||world>15||px>=2048||py>=2048||!out||cap<4096)return 0;
  uint8_t staged[4096];
  if(!CtTeDiscoveryMask(h,world,staged,sizeof staged))return 0;
  unsigned at=(py/32)*64+px/32;
  if(!staged[at])return 0;
  staged[at]=2;memcpy(out,staged,sizeof staged);return 1;
}
#endif
