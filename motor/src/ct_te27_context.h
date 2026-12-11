#ifndef CT_TE27_CONTEXT_H
#define CT_TE27_CONTEXT_H
#include <stdint.h>
#include <stddef.h>
/* Diagnostic fingerprint only: not cryptographic authentication. */
static inline uint64_t CtTe27Fingerprint(const uint8_t *p, size_t n) {
  uint64_t h = UINT64_C(14695981039346656037);
  for (size_t i=0; i<n; ++i) { h ^= p[i]; h *= UINT64_C(1099511628211); }
  return h;
}
typedef struct {
  uint64_t fingerprint;
  int length, loc, obj, pc, op, table, index, story;
} CtTe27Key;
static inline int CtTe27ContextMatches(const CtTe27Key *a, const CtTe27Key *b,
                                     int party, int visible, int choice) {
  if (!a || !b || party != 1 || visible != 1 || choice != 0) return 0;
  if (a->length <= 0 || a->pc < 0 || a->pc >= a->length ||
      a->loc < 0 || a->loc > 511 || a->obj < 0 || a->obj >= 64 ||
      a->table < 0 || a->index < 0 || a->index > 255 ||
      a->story < 0 || a->story > 255 ||
      (a->op != 0xBB && a->op != 0xC1 && a->op != 0xC2)) return 0;
  return a->fingerprint == b->fingerprint && a->length == b->length &&
    a->loc == b->loc && a->obj == b->obj && a->pc == b->pc &&
    a->op == b->op && a->table == b->table && a->index == b->index &&
    a->story == b->story;
}
#endif
