/* Diagnostic capture of the actual field OAM emission, not an HD authorization.
 * No game data, no writes to the engine's buffers, no heap allocation.
 * A successful capture only proves consistency of the observed OAM records
 * within the instrumented draw pass; it is not proof of final visibility,
 * asset identity, live VRAM, colour math or other unobserved writers. */
#ifndef CT_HD_FRAME_AUDIT_H
#define CT_HD_FRAME_AUDIT_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <inttypes.h>

enum { CT_FRAME_OAM_COUNT=128, CT_FRAME_OAM_BYTES=0x220 };
typedef struct {
  uint8_t valid, obj, frame, piece, pieces, hi, main[4];
  uint16_t anchor_x, anchor_y;
} CtHdFramePiece;
typedef struct {
  uint64_t pass;
  int active, failed, complete;
  const uint8_t *context;
  CtHdFramePiece slot[CT_FRAME_OAM_COUNT];
} CtHdFrameAudit;

static inline int CtHdFrameBegin(CtHdFrameAudit *a, const uint8_t *context) {
  if (!a) return 0;
  a->active=0; a->failed=0; a->complete=0; a->context=NULL;
  memset(a->slot,0,sizeof a->slot);
  if (!context || a->pass==UINT64_MAX) return 0;
  ++a->pass; a->context=context; a->active=1; return 1;
}
static inline void CtHdFrameAbort(CtHdFrameAudit *a) {
  if (a) { a->active=0; a->failed=1; a->complete=0; a->context=NULL; }
}
/* Input points to the actual OAM mirror AFTER the corresponding main+high
 * copy; unknown template/frame, duplicate slot, context mismatch and bad
 * piece count are refused rather than guessed. */
static inline int CtHdFrameRecord(CtHdFrameAudit *a,const uint8_t *context,
    const uint8_t *oam,size_t bytes,int slot,int obj,int frame,int piece,int pieces,
    unsigned anchor_x,unsigned anchor_y) {
  if (!a || !a->active || a->failed) return 0;
  if (a->context!=context || !oam || bytes!=CT_FRAME_OAM_BYTES ||
      slot<0 || slot>=CT_FRAME_OAM_COUNT || obj<0 || obj>=64 ||
      frame<0 || frame>=255 || piece<0 || piece>=pieces ||
      (pieces!=4 && pieces!=8 && pieces!=12 && pieces!=24) ||
      anchor_x>511 || anchor_y>511 || a->slot[slot].valid) {
    a->failed=1; return 0;
  }
  CtHdFramePiece *p=&a->slot[slot];
  *p=(CtHdFramePiece){.valid=1,.obj=(uint8_t)obj,.frame=(uint8_t)frame,
    .piece=(uint8_t)piece,.pieces=(uint8_t)pieces,.anchor_x=(uint16_t)anchor_x,
    .anchor_y=(uint16_t)anchor_y};
  memcpy(p->main,oam+slot*4,4);
  p->hi=(uint8_t)((oam[0x200+slot/4]>>((slot&3)*2))&3);
  return 1;
}
/* Match all records against the final mirror and require every piece of each
 * claimed actor exactly once, with one frame and one anchor. This is conservative:
 * any inconsistent record rejects the entire pass, preserving vanilla output. */
static inline int CtHdFrameFinish(CtHdFrameAudit *a,const uint8_t *context,
    const uint8_t *oam,size_t bytes) {
  if (!a || !a->active) return 0;
  a->active=0;
  if (a->failed || a->context!=context || !oam || bytes!=CT_FRAME_OAM_BYTES) {
    a->failed=1; return 0;
  }
  uint32_t mask[64]={0};
  const CtHdFramePiece *first[64]={0};
  for (int i=0;i<CT_FRAME_OAM_COUNT;++i) {
    const CtHdFramePiece *p=&a->slot[i];
    if (!p->valid) continue;
    if (memcmp(p->main,oam+i*4,4) || p->hi!=((oam[0x200+i/4]>>((i&3)*2))&3)) goto reject;
    const CtHdFramePiece *f=first[p->obj];
    if (!f) first[p->obj]=p;
    else if (f->frame!=p->frame || f->pieces!=p->pieces ||
        f->anchor_x!=p->anchor_x || f->anchor_y!=p->anchor_y) goto reject;
    uint32_t bit=UINT32_C(1)<<p->piece;
    if (mask[p->obj]&bit) goto reject;
    mask[p->obj]|=bit;
  }
  for (int i=0;i<64;++i) if (first[i] &&
      mask[i]!=((UINT32_C(1)<<first[i]->pieces)-1)) goto reject;
  a->complete=1; return 1;
reject:
  a->failed=1; return 0;
}
/* Raw coordinates are the mirror's 9-bit X and 8-bit Y. The anchor comes
 * from the producer's screen anchor; no projection or crop is inferred. */
static inline void CtHdFrameTrace(const CtHdFrameAudit *a,FILE *out) {
  if (!a || a->active || a->failed || !a->complete || !a->pass || !out) return;
  unsigned count=0;
  for(int i=0;i<CT_FRAME_OAM_COUNT;++i) {
    const CtHdFramePiece *p=&a->slot[i];
    if(!p->valid) continue;
    fprintf(out,"[hd-frame] pass=%" PRIu64 " obj=%u frame=%u piece=%u/%u slot=%d x9=%u y8=%u size=%u priority=%u anchor9=%u,%u\n",
      a->pass,(unsigned)p->obj,(unsigned)p->frame,(unsigned)p->piece,(unsigned)p->pieces,i,
      (unsigned)p->main[0]+((unsigned)(p->hi&1)<<8),(unsigned)p->main[1],
      p->hi&2?16u:8u,(unsigned)(p->main[3]>>4)&3u,
      (unsigned)p->anchor_x,(unsigned)p->anchor_y);
    ++count;
  }
  fprintf(out,"[hd-frame-end] pass=%" PRIu64 " pieces=%u diagnostic_only=1\n",a->pass,count);
}
#endif
