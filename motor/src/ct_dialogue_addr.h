/* Canonical file offset for dialogue assets. No ROM data or translation. */
#ifndef CT_DIALOGUE_ADDR_H
#define CT_DIALOGUE_ADDR_H
#include <stdint.h>
static inline int CtDialogueAssetId(uint32_t a) {
  if (a > 0xFFFFFFu) return -1;
  unsigned bank = a >> 16, low = a & 0xFFFFu;
  if (bank >= 0xC0) return (int)(((bank - 0xC0) << 16) | low);
  if (bank >= 0x40 && bank <= 0x7D)
    return (int)(0x400000u | ((bank - 0x40) << 16) | low);
  return -1;
}
#endif
