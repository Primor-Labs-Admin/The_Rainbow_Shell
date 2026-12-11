/* Optional observation of actual graphics transfers. No mod content, no
 * renderer substitution and no authority to mutate memory. Events are
 * incomplete until all writers are covered; never infer provenance from silence. */
#ifndef CT_TRANSFER_ORIGIN_H
#define CT_TRANSFER_ORIGIN_H
#include <stdint.h>
typedef enum {
  CT_TRANSFER_RESET, CT_TRANSFER_DECOMPRESS, CT_TRANSFER_BLIT,
  CT_TRANSFER_WRAM_UNKNOWN, CT_TRANSFER_VRAM_UNKNOWN, CT_TRANSFER_VRAM_UPLOAD
} CtTransferKind;
typedef struct {
  CtTransferKind kind;
  const uint8_t *context; /* WRAM identity, NULL for generic host writes */
  uint32_t source; /* 24-bit bus address, or compressed packet file offset for DECOMPRESS */
  uint32_t destination; /* WRAM bank $7F byte offset or VRAM word address */
  uint32_t length; /* bytes actually written */
  unsigned horizontal_flip;
} CtTransferEvent;
typedef void (*CtTransferObserver)(const CtTransferEvent *);
extern CtTransferObserver g_ctTransferObserver;
static inline uint32_t CtTransferBlitSource(unsigned bank, unsigned address, unsigned offset, int flip) {
  bank &= 255u; address &= 65535u;
  if (flip) return (bank << 16) + address + offset;
  if (bank != 0x7fu && bank != 0xd2u && bank != 0xd3u && bank != 0xd4u) bank = 0xd5u;
  return (bank << 16) + ((address + offset) & 65535u);
}
static inline void CtTransferReport(CtTransferKind kind, const uint8_t *context,
                                    uint32_t source, uint32_t destination,
                                    uint32_t length, unsigned flip) {
  if (g_ctTransferObserver) {
    const CtTransferEvent event = {kind, context, source, destination, length, flip};
    g_ctTransferObserver(&event);
  }
}
// Report an ordinary flat WRAM write. Only bytes in the 7F page can
// invalidate the graphics ledger; clip at the physical end, never wrap
// a flat access into the start of 7F. Wrapped callers report bank offsets
// explicitly. Report even when the written value equals the previous byte.
static inline void CtTransferFlatUnknown(const uint8_t* context,
                                         uint32_t flat, uint32_t length) {
  if (!g_ctTransferObserver || !length || flat>=0x20000u) return;
  if (length>0x20000u-flat) length=0x20000u-flat;
  if (flat<0x10000u) {
    uint32_t skip=0x10000u-flat;
    if (length<=skip) return;
    flat+=skip;length-=skip;
  }
  CtTransferReport(CT_TRANSFER_WRAM_UNKNOWN,context,0,flat-0x10000u,length,0);
}
#endif
