/* Experimental Linux local HD resource reader. No production caller.
 * Manifest descriptors must come from the host's validated installed manifest,
 * not a mod-controlled authorization flag. Hashes are integrity, not identity. */
#ifndef CT_HD_LOCAL_H
#define CT_HD_LOCAL_H
#include "ct_hd_audited_render.h"
typedef struct CtHdLocal CtHdLocal;
typedef struct {
  const char* name;
  unsigned w,h;
  uint8_t sha256[32];
} CtHdLocalAtlasSpec;
/* dirfd is an already opened trusted hd directory; caller retains it.
 * Descriptors must be stable during the call. No symlinks or nested paths.
 * Returned handle owns all bytes; no borrowed views escape. */
CtHdLocal* CtHdLocalOpen(int dirfd,unsigned factor,const uint8_t index_hash[32],
                        const CtHdLocalAtlasSpec* specs,size_t count);
void CtHdLocalClose(CtHdLocal* local);
CtHdRenderResult CtHdLocalRender(const CtHdLocal* local,
    const CtHdProofSnapshot* proof,const CtMotFrame* cur,const CtMotFrame* prev,
    const uint8_t* fb,const uint8_t* baseline,size_t baseline_bytes,unsigned k,
    CtFieldNativeCapture* capture,uint8_t* captured,size_t captured_bytes,
    CtHdNativeBinding* bindings,size_t binding_count,uint8_t* out,size_t out_bytes);
/* Host-only, synchronous session. Anchor is trusted; every subsequent
 * component of the relative mods root, mod ID and hd is opened no-follow.
 * Manifest hash and epoch are supplied by the host's selection snapshot.
 * Reload revokes first, even on failure. Selection/removal must revoke or
 * change epoch before another draw. No watcher and no production caller. */
typedef struct CtHdSession CtHdSession;
CtHdSession* CtHdSessionNew(void);
void CtHdSessionRevoke(CtHdSession* session);
void CtHdSessionFree(CtHdSession* session);
int CtHdSessionLoad(CtHdSession* session,int anchor,const char* root,
    const char* mod_id,const uint8_t manifest_hash[32],uint64_t epoch);
CtHdRenderResult CtHdSessionRender(CtHdSession* session,uint64_t epoch,
    const CtHdProofSnapshot* proof,const CtMotFrame* cur,const CtMotFrame* prev,
    const uint8_t* fb,const uint8_t* baseline,size_t baseline_bytes,unsigned k,
    CtFieldNativeCapture* capture,uint8_t* captured,size_t captured_bytes,
    CtHdNativeBinding* bindings,size_t binding_count,uint8_t* out,size_t out_bytes);
/* Experimental reader of an immutable, independently verified ORIGINAL CTAS.
 * Expected size/hash come from the trusted conversion recipe, never a mod.
 * No overlay, patch hook, global RomView or ROM bytes are used. The caller
 * still must establish full live coverage before using a proof callback. */
typedef struct CtHdOriginal CtHdOriginal;
CtHdOriginal* CtHdOriginalOpen(int datafd,size_t expected_size,const uint8_t expected_hash[32]);
void CtHdOriginalClose(CtHdOriginal* source);
int CtHdOriginalRead(void* source,const CtOriginTile* tile,uint8_t out[32]);
#endif
