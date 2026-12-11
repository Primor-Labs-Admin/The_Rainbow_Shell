/* CTIX v1: external HD index, little endian, no executable data.
 * A valid catalog is NOT authority. The proof callback belongs to the host,
 * must establish independent provenance and palette fidelity, and must not
 * derive its answer from this catalog or a diagnostic equality alone. */
#ifndef CT_HD_INDEX_H
#define CT_HD_INDEX_H
#include "ct_hd_native.h"
enum { CT_HD_INDEX_HEADER=20, CT_HD_INDEX_RECORD=32, CT_HD_INDEX_MAX=262144 };
typedef struct {
  uint32_t source,offset,atlas,x,y;
  uint8_t kind,palette,index,rgb[3];
} CtHdIndexEntry;
typedef struct {
  const uint8_t* bytes;
  size_t length;
  unsigned factor,count,atlas_count;
} CtHdIndex;
typedef int (*CtHdSourceProof)(void* ctx,const CtMotFrame* frame,unsigned record,
                               const CtHdIndexEntry* entry);
static inline uint32_t CtHdRead32(const uint8_t* p) {
  return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline CtHdIndexEntry CtHdIndexRead(const uint8_t* p) {
  CtHdIndexEntry e={0};
  e.kind=p[0];e.palette=p[1];e.index=p[2];
  e.source=CtHdRead32(p+4);e.offset=CtHdRead32(p+8);
  e.atlas=CtHdRead32(p+12);e.x=CtHdRead32(p+16);e.y=CtHdRead32(p+20);
  memcpy(e.rgb,p+24,3);return e;
}
static inline int CtHdIndexCompare(const CtHdIndexEntry* a,const CtHdIndexEntry* b) {
#define CT_HD_CMP(field) if(a->field!=b->field)return a->field<b->field?-1:1
  CT_HD_CMP(kind);CT_HD_CMP(source);CT_HD_CMP(offset);CT_HD_CMP(palette);CT_HD_CMP(index);
#undef CT_HD_CMP
  return 0;
}
static inline int CtHdIndexEntryValid(const CtHdIndexEntry* e) {
  if (e->palette>7 || e->index<1 || e->index>15) return 0;
  if (e->kind==CT_ORIGIN_BUS) return e->source>=0xc00000u && e->source<=0xffffe0u &&
      (e->source&65535u)<=65504u && !e->offset;
  if (e->kind==CT_ORIGIN_PACKET) return e->source<0x400000u &&
      e->offset<=65504u && !(e->offset&31u);
  return 0;
}
/* Buffer and atlases must remain immutable/alive while the view is used.
 * Strict validation is atomic: clear destination even when rejected. */
static inline int CtHdIndexOpen(CtHdIndex* out,const uint8_t* p,size_t n,
                               const CtHdAtlas* atlas,size_t atlas_count) {
  if (!out) return 0;
  memset(out,0,sizeof *out);
  if (!p || n<CT_HD_INDEX_HEADER || memcmp(p,"CTIX",4) || CtHdRead32(p+4)!=1 ||
      !atlas || !atlas_count || atlas_count>1024) return 0;
  unsigned k=CtHdRead32(p+8), count=CtHdRead32(p+12), ac=CtHdRead32(p+16);
  if ((k!=2 && k!=4) || !count || count>CT_HD_INDEX_MAX || ac!=atlas_count ||
      n!=CT_HD_INDEX_HEADER+(size_t)count*CT_HD_INDEX_RECORD) return 0;
  size_t total=0;
  for (unsigned i=0;i<ac;++i) {
    size_t bytes;
    if (!atlas[i].rgba || atlas[i].w%k || atlas[i].h%k ||
        !CtHdSize(atlas[i].w,atlas[i].h,4,&bytes) || atlas[i].bytes!=bytes ||
        bytes>128u*1024u*1024u-total) return 0;
    total+=bytes;
  }
  CtHdIndexEntry prev={0};
  for (unsigned i=0;i<count;++i) {
    const uint8_t* r=p+CT_HD_INDEX_HEADER+(size_t)i*CT_HD_INDEX_RECORD;
    CtHdIndexEntry e=CtHdIndexRead(r);
    if (r[3] || r[27] || CtHdRead32(r+28) || !CtHdIndexEntryValid(&e) ||
        e.atlas>=ac || (i && CtHdIndexCompare(&prev,&e)>=0)) return 0;
    unsigned w=atlas[e.atlas].w/k,h=atlas[e.atlas].h/k;
    if (w<8 || h<8 || e.x>w-8 || e.y>h-8) return 0;
    prev=e;
  }
  *out=(CtHdIndex){p,n,k,count,ac};return 1;
}
static inline int CtHdIndexLookup(const CtHdIndex* ix,const CtMotOriginPixel* p,CtHdIndexEntry* out) {
  if (!ix || !ix->bytes || !p || !out || !ix->count || ix->count>CT_HD_INDEX_MAX ||
      ix->length!=CT_HD_INDEX_HEADER+(size_t)ix->count*CT_HD_INDEX_RECORD) return 0;
  CtHdIndexEntry key={.source=p->source,.offset=p->offset,.kind=p->kind,.palette=p->palette,.index=p->index};
  if (!CtHdIndexEntryValid(&key) || p->u>7 || p->v>7 || p->flags>7) return 0;
  unsigned lo=0,hi=ix->count;
  while(lo<hi) {
    unsigned mid=lo+(hi-lo)/2;
    CtHdIndexEntry e=CtHdIndexRead(ix->bytes+CT_HD_INDEX_HEADER+(size_t)mid*CT_HD_INDEX_RECORD);
    int cmp=CtHdIndexCompare(&e,&key);
    if(cmp<0) lo=mid+1;
    else if(cmp>0) hi=mid;
    else { *out=e;return 1; }
  }
  return 0;
}
/* Output is cleared before any decision. A missing/refusing proof callback
 * yields zero authorized bindings even if every catalog entry matches. */
static inline unsigned CtHdIndexBind(const CtHdIndex* ix,const CtMotFrame* frame,
    unsigned factor,CtHdSourceProof proof,void* ctx,CtHdNativeBinding* out,size_t count) {
  if (!out || count>CT_MOT_MAXSPX) return 0;
  memset(out,0,count*sizeof *out);
  if (!ix || ix->factor!=factor || !frame || !proof || frame->nspx<0 ||
      (size_t)frame->nspx>count) return 0;
  unsigned bound=0;
  for (int i=0;i<frame->nspx;++i) {
    CtHdIndexEntry e;
    if (frame->spx[i].hole || !CtHdIndexLookup(ix,&frame->origin[i],&e) ||
        e.rgb[0]!=frame->spx[i].r || e.rgb[1]!=frame->spx[i].g || e.rgb[2]!=frame->spx[i].b ||
        proof(ctx,frame,(unsigned)i,&e)!=1) continue;
    out[i].expected=frame->origin[i];out[i].atlas=e.atlas;out[i].x=e.x;out[i].y=e.y;
    memcpy(out[i].rgb,e.rgb,3);out[i].authorized=1;++bound;
  }
  return bound;
}
#endif
