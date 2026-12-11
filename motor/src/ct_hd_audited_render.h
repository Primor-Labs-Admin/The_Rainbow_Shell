/* Synchronous, conservative HD presentation path. No caller in production:
 * the host must prove coverage before using it. The original renderer remains
 * the reference, and every failure retains its exact output. No mod data
 * can provide coverage, draw stamps, or the trusted source reader.
 */
#ifndef CT_HD_AUDITED_RENDER_H
#define CT_HD_AUDITED_RENDER_H
#include "ct_hd_origin_proof.h"

typedef enum { CT_HD_RENDER_INVALID=0, CT_HD_RENDER_BASELINE=1,
               CT_HD_RENDER_COMPOSED=2 } CtHdRenderResult;
/* Inputs are immutable during this call. All scratch/output/input buffers
 * are disjoint. No cached capture or binding is accepted. Scratch memory
 * is caller-owned, and the output is never the game's original framebuffer.
 * COMPOSED means the compositor ran with at least one authorized binding,
 * not necessarily that any visible pixel changed. */
static inline CtHdRenderResult CtHdRenderAudited(
    const CtHdProofSnapshot* proof,const CtMotFrame* cur,const CtMotFrame* prev,
    const uint8_t* fb,const uint8_t* baseline,size_t baseline_bytes,
    unsigned k,const CtHdIndex* ix,const CtHdAtlas* atlas,size_t atlas_count,
    CtFieldNativeCapture* capture,uint8_t* captured,size_t captured_bytes,
    CtHdNativeBinding* bindings,size_t binding_count,uint8_t* out,size_t out_bytes) {
  size_t bytes;
  if (!cur || !baseline || !out || cur->w<1 || cur->w>CT_MOT_W ||
      (k!=2 && k!=4) || !CtHdSize((unsigned)cur->w*k,CT_MOT_H*k,3,&bytes) ||
      baseline_bytes<bytes || out_bytes<bytes) return CT_HD_RENDER_INVALID;
  memcpy(out,baseline,bytes);
  if (!proof || proof->frame!=cur || !prev || !fb || !ix || !atlas ||
      !capture || !captured || captured_bytes<bytes || !bindings ||
      binding_count>CT_MOT_MAXSPX || cur->nspx<1 ||
      (size_t)cur->nspx>binding_count) return CT_HD_RENDER_BASELINE;
  /* Revalidate the exact catalog/atlas pair; no trust in a forged view.
   * Ownership and local-file hash validation remain the loader's duty. */
  CtHdIndex validated;
  if (!CtHdIndexOpen(&validated,ix->bytes,ix->length,atlas,atlas_count) ||
      validated.factor!=k) return CT_HD_RENDER_BASELINE;
  if (!CtHdBindAuditedSnapshot(&validated,proof,k,bindings,binding_count))
    return CT_HD_RENDER_BASELINE;
  /* Capture directly from the same current native render, not an old
   * sidecar. Reject if it cannot reproduce the caller's baseline. */
  if (!CtFieldRasterNativeCapture(cur,prev,fb,cur->w,256,(int)k,captured,capture) ||
      memcmp(captured,baseline,bytes) || proof->draw!=cur->origin_draw ||
      proof->revision!=cur->origin_revision || proof->revision!=proof->ledger->revision) {
    memset(bindings,0,binding_count*sizeof *bindings);
    return CT_HD_RENDER_BASELINE;
  }
  int ok=CtHdApplyNative(cur,k,capture,baseline,bytes,bindings,binding_count,
                        atlas,atlas_count,out,out_bytes);
  memset(bindings,0,binding_count*sizeof *bindings);
  if (!ok) { memcpy(out,baseline,bytes);return CT_HD_RENDER_BASELINE; }
  return CT_HD_RENDER_COMPOSED;
}
#endif
