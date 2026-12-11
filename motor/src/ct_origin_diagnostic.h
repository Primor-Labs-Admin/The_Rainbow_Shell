/* Diagnostic comparison only. Equality is a consistency check for an
 * already recorded candidate, never an identity lookup or permission to draw. */
#ifndef CT_ORIGIN_DIAGNOSTIC_H
#define CT_ORIGIN_DIAGNOSTIC_H
#include "ct_origin_ledger.h"
typedef enum {
  CT_ORIGIN_DIAG_UNKNOWN, CT_ORIGIN_DIAG_UNAVAILABLE,
  CT_ORIGIN_DIAG_MATCH, CT_ORIGIN_DIAG_MISMATCH
} CtOriginDiag;
static inline uint8_t CtOriginReverseByte(uint8_t v) {
  v=(uint8_t)(((v&0x55u)<<1)|((v>>1)&0x55u));
  v=(uint8_t)(((v&0x33u)<<2)|((v>>2)&0x33u));
  return (uint8_t)((v<<4)|(v>>4));
}
static inline CtOriginDiag CtOriginCompareTile(const CtOriginTile *t,
                                               const uint8_t *src,
                                               size_t len,
                                               const uint16_t *words) {
  if (!t || (t->kind!=CT_ORIGIN_BUS && t->kind!=CT_ORIGIN_PACKET) ||
      t->flip>1 || !words) return CT_ORIGIN_DIAG_UNKNOWN;
  if (!src || len<32) return CT_ORIGIN_DIAG_UNAVAILABLE;
  for (unsigned i=0;i<32;++i) {
    uint8_t want=t->flip?CtOriginReverseByte(src[i]):src[i];
    uint8_t got=(uint8_t)(words[i>>1]>>((i&1u)*8u));
    if (want!=got) return CT_ORIGIN_DIAG_MISMATCH;
  }
  return CT_ORIGIN_DIAG_MATCH;
}
#endif
