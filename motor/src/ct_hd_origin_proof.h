/* Independent HD proof gate for a synchronously audited live field snapshot.
 * The observer ledger is not by itself authoritative. Only a trusted host
 * whose complete writer/context coverage has been established may attest
 * these prerequisites. No production caller attests them yet.
 * No mod file, diagnostic match, or environment variable supplies this gate.
 */
#ifndef CT_HD_ORIGIN_PROOF_H
#define CT_HD_ORIGIN_PROOF_H
#include "ct_hd_index.h"
#include "ct_origin_diagnostic.h"

enum {
  CT_HD_PROOF_WRAM_COMPLETE=1,
  CT_HD_PROOF_VRAM_COMPLETE=2,
  CT_HD_PROOF_LIVE_FIELD=4,
  CT_HD_PROOF_ORIGINAL_SOURCE=8,
  CT_HD_PROOF_PALETTE_LIVE=16,
  CT_HD_PROOF_REQUIRED=31
};
/* Read from the trusted original local data source, not the catalog,
 * current VRAM, a modified CTMD table, or a search by tile equality. */
typedef int (*CtHdReadOriginal)(void*,const CtOriginTile*,uint8_t out[32]);
typedef struct {
  unsigned coverage;
  const CtOriginLedger* ledger;
  const uint8_t* ram;
  size_t ram_bytes;
  const uint16_t* vram;
  size_t vram_words;
  const uint8_t* cgram;
  size_t cgram_bytes;
  const CtMotFrame* frame;
  CtHdReadOriginal read_original;
  void* original_ctx;
  uint64_t draw, revision; /* copied from the original observed draw, not a later query */
} CtHdProofSnapshot;
typedef struct {
  const CtHdProofSnapshot* s;
  CtOriginTile projected[CT_ORIGIN_TILES];
  uint8_t verified[CT_ORIGIN_TILES]; /* 0 unchecked, 1 refused, 2 consistent */
} CtHdProofWork;
static inline unsigned CtHdPaletteExpand(unsigned v) {
  return (v<<3)|(v>>2);
}
static inline int CtHdProofRecord(void* ctx,const CtMotFrame* f,unsigned record,
                                   const CtHdIndexEntry* e) {
  CtHdProofWork* work=ctx;
  const CtHdProofSnapshot* s=work->s;
  if (!f || f!=s->frame || !e || record>=(unsigned)f->nspx) return 0;
  const CtMotOriginPixel* p=&f->origin[record];
  if (p->tile>=CT_ORIGIN_TILES || p->u>7 || p->v>7 || p->flags>7 ||
      p->palette>7 || p->index<1 || p->index>15 || f->spx[record].hole ||
      f->spx[record].pal!=p->palette) return 0;
  const CtOriginTile* t=&work->projected[p->tile];
  /* Identity is established by tracked transfers, not equality; two equal
   * tiles with different source IDs must remain different. */
  if (!t->kind || t->kind!=p->kind || t->source!=p->source ||
      t->offset!=p->offset || t->flip!=((p->flags>>2)&1u) ||
      e->kind!=p->kind || e->source!=p->source || e->offset!=p->offset ||
      e->palette!=p->palette || e->index!=p->index) return 0;
  const uint16_t* words=s->vram+(size_t)p->tile*16;
  if (!work->verified[p->tile]) {
    uint8_t bytes[32];
    work->verified[p->tile]=1;
    if (s->read_original(s->original_ctx,t,bytes)==1 &&
        CtOriginCompareTile(t,bytes,sizeof bytes,words)==CT_ORIGIN_DIAG_MATCH)
      work->verified[p->tile]=2;
  }
  if (work->verified[p->tile]!=2) return 0;
  unsigned bit=7-p->u, a=words[p->v], b=words[p->v+8];
  unsigned ix=((a>>bit)&1u)|(((a>>(8+bit))&1u)<<1)|
              (((b>>bit)&1u)<<2)|(((b>>(8+bit))&1u)<<3);
  if (ix!=p->index) return 0;
  size_t at=0x100u+32u*p->palette+2u*ix;
  unsigned c=(unsigned)s->cgram[at]|(unsigned)s->cgram[at+1]<<8;
  unsigned red=CtHdPaletteExpand(c&31u), green=CtHdPaletteExpand((c>>5)&31u),
           blue=CtHdPaletteExpand((c>>10)&31u);
  return red==e->rgb[0] && green==e->rgb[1] && blue==e->rgb[2] &&
         red==f->spx[record].r && green==f->spx[record].g && blue==f->spx[record].b;
}
/* All input buffers must belong to one current field draw, be immutable
 * and disjoint from output, including the queue-projected VRAM used by
 * fieldOamDraw. Call only synchronously before any simulation/write/reset;
 * discard bindings when that frame changes. Unknown or unsupported scope
 * produces zero bindings, never a partial guess. */
static inline unsigned CtHdBindAuditedSnapshot(const CtHdIndex* ix,
    const CtHdProofSnapshot* s,unsigned factor,CtHdNativeBinding* out,size_t count) {
  if (!out || count>CT_MOT_MAXSPX) return 0;
  memset(out,0,count*sizeof *out);
  if (!s || s->coverage!=CT_HD_PROOF_REQUIRED || !s->ledger || !s->ram ||
      s->ram_bytes!=0x20000u || !s->vram || s->vram_words!=0x8000u ||
      !s->cgram || s->cgram_bytes!=512u || !s->frame || !s->frame->valid ||
      !s->read_original || s->ledger->context!=s->ram || !s->draw || !s->revision ||
      s->draw!=s->frame->origin_draw || s->revision!=s->frame->origin_revision ||
      s->revision!=s->ledger->revision) return 0;
  CtHdProofWork work={0};work.s=s;
  if (!CtOriginProjectQueue(s->ledger,s->ram,work.projected)) return 0;
  unsigned bound=CtHdIndexBind(ix,s->frame,factor,CtHdProofRecord,&work,out,count);
  if (s->revision!=s->ledger->revision || s->draw!=s->frame->origin_draw ||
      s->revision!=s->frame->origin_revision) {
    memset(out,0,count*sizeof *out);return 0;
  }
  return bound;
}
#endif
