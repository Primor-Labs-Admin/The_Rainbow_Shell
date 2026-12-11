/* Presentation provenance ledger. A candidate is NOT proof until every
 * writer for the context has been observed. This ledger never writes WRAM/VRAM. */
#ifndef CT_ORIGIN_LEDGER_H
#define CT_ORIGIN_LEDGER_H
#include "ct_transfer_origin.h"
#include <string.h>
enum { CT_ORIGIN_TILES = 2048 };
typedef enum { CT_ORIGIN_NONE, CT_ORIGIN_BUS, CT_ORIGIN_PACKET } CtOriginKind;
typedef struct {
  uint32_t source, offset;
  uint8_t kind, flip;
} CtOriginTile;
typedef struct {
  const uint8_t *context;
  uint64_t revision; /* zero is exhausted/unusable, never wraps into an old ticket */
  CtOriginTile wram[CT_ORIGIN_TILES], vram[CT_ORIGIN_TILES];
} CtOriginLedger;
static inline void CtOriginLedgerInit(CtOriginLedger *m, const uint8_t *context) {
  memset(m,0,sizeof *m); m->context=context; m->revision=1;
}
/* Reset an initialized ledger without reusing a revision. */
static inline void CtOriginLedgerReset(CtOriginLedger *m) {
  memset(m->wram,0,sizeof m->wram);memset(m->vram,0,sizeof m->vram);
  if (m->revision) ++m->revision;
}
/* Every tile touched by even one unknown byte loses its candidate. */
static inline void CtOriginInvalidate(CtOriginTile *tiles, uint32_t dst, uint32_t len) {
  if (!len) return;
  if (len >= 65536u) { memset(tiles,0,CT_ORIGIN_TILES*sizeof *tiles); return; }
  dst &= 65535u;
  for (uint32_t n=0;n<len;) {
    uint32_t pos=(dst+n)&65535u, step=32u-(pos&31u);
    tiles[pos>>5]=(CtOriginTile){0};
    n+=step;
  }
}
/* Mirrors a VRAM upload into a separate destination ledger. Odd, unaligned,
 * oversized or foreign-source copies invalidate rather than invent identity. */
static inline void CtOriginUpload(CtOriginTile *out, const CtOriginTile *wram,
                                  uint32_t dst, uint32_t src, uint32_t len) {
  CtOriginInvalidate(out,dst,len);
  if (!wram || len>65536u || ((dst|src|len)&31u)) return;
  for (uint32_t n=0;n<len;n+=32)
    out[((dst+n)&65535u)>>5]=wram[((src+n)&65535u)>>5];
}
static inline void CtOriginLedgerApply(CtOriginLedger *m,const CtTransferEvent *e) {
  if (!m || !e) return;
  int same=m->context && e->context==m->context;
  uint32_t d=e->destination, n=e->length;
  if (same || e->kind==CT_TRANSFER_VRAM_UNKNOWN || e->kind==CT_TRANSFER_VRAM_UPLOAD ||
      e->kind>CT_TRANSFER_VRAM_UPLOAD) {
    if (m->revision) ++m->revision;
  }
  if (!m->revision) { CtOriginLedgerReset(m); return; }
  switch(e->kind) {
    case CT_TRANSFER_RESET:
      if (same) CtOriginLedgerReset(m);
      break;
    case CT_TRANSFER_VRAM_UNKNOWN:
      CtOriginInvalidate(m->vram,(d&32767u)*2,n);
      break;
    case CT_TRANSFER_VRAM_UPLOAD:
      CtOriginUpload(m->vram,same && (e->source>>16)==0x7fu ? m->wram : NULL,
                     (d&32767u)*2,e->source&65535u,n);
      break;
    case CT_TRANSFER_WRAM_UNKNOWN:
      if (same) CtOriginInvalidate(m->wram,d,n);
      break;
    case CT_TRANSFER_DECOMPRESS:
      if (!same) break;
      CtOriginInvalidate(m->wram,d,n);
      if (d>=65536u || n>65536u-d || (d&31u) || e->source>=0x400000u) break;
      for (uint32_t i=0;i+32u<=n;i+=32u)
        m->wram[(d+i)>>5]=(CtOriginTile){e->source,i,CT_ORIGIN_PACKET,0};
      break;
    case CT_TRANSFER_BLIT: {
      if (!same) break;
      CtOriginTile tile={0};
      uint32_t s=e->source;
      if (n==32 && d<65536u && !(d&31u) && e->horizontal_flip<=1) {
        if (s>=0xc00000u && s<=0xffffe0u && (s&65535u)<=65504u)
          tile=(CtOriginTile){s,0,CT_ORIGIN_BUS,(uint8_t)e->horizontal_flip};
        else if ((s>>16)==0x7fu && !(s&31u)) {
          /* Snapshot before invalidating: a self-copy can flip in place. */
          tile=m->wram[(s&65535u)>>5];
          if (tile.kind) tile.flip^=(uint8_t)e->horizontal_flip;
        }
      }
      CtOriginInvalidate(m->wram,d,n);
      if (tile.kind) m->wram[d>>5]=tile;
      break;
    }
    default:
      /* Unknown event types cannot preserve authority. */
      CtOriginLedgerReset(m);
      break;
  }
}
/* Diagnostic only: no implicit trust/activation. Caller owns the snapshot.
 * Project the same pending DMA queue read by fieldOamDraw, without editing it.
 * Invalid source context / absent queue returns all unknown. */
static inline uint32_t CtOriginRead16(const uint8_t *r,unsigned at) {
  return (uint32_t)r[at] | ((uint32_t)r[at+1]<<8);
}
static inline int CtOriginProjectQueue(const CtOriginLedger *m,const uint8_t *r,
                                       CtOriginTile *out) {
  if (!out) return 0;
  if (m && (out==m->vram || out==m->wram)) return 0;
  memset(out,0,CT_ORIGIN_TILES*sizeof *out);
  if (!m || !m->revision || !r || r!=m->context) return 0;
  memcpy(out,m->vram,sizeof m->vram);
  for (unsigned q=0;q<0x80 && r[0x09a0+q];q+=2)
    for (unsigned ab=0;ab<2;++ab) {
      uint32_t d=CtOriginRead16(r,0x0950+ab*0x20+q);
      uint32_t s=CtOriginRead16(r,0x0940+ab*0x20+q);
      uint32_t n=CtOriginRead16(r,0x0980+ab*0x10+q);
      CtOriginUpload(out,m->wram,(d&32767u)*2,s,n?n:65536u);
    }
  return 1;
}
#endif
