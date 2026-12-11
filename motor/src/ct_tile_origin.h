/* Read-only tile identity for presentation. Byte equality is not provenance
 * when multiple source locations share a tile. Ambiguous tiles stay original. */
#ifndef CT_TILE_ORIGIN_H
#define CT_TILE_ORIGIN_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
typedef struct {
  uint8_t bytes[32];
  uint32_t sheet, block;
  unsigned state; /* 0 empty, 1 unique, 2 ambiguous */
} CtTileOriginSlot;
typedef struct {
  CtTileOriginSlot *slots;
  size_t capacity;
  int invalid;
} CtTileOrigin;
static inline int CtTileOriginInit(CtTileOrigin *m, CtTileOriginSlot *slots, size_t capacity) {
  if (!m) return 0;
  m->slots = NULL; m->capacity = 0; m->invalid = 1;
  if (!slots || !capacity || capacity > 262144 || (capacity & (capacity - 1))) return 0;
  memset(slots, 0, capacity * sizeof(*slots));
  m->slots = slots; m->capacity = capacity; m->invalid = 0;
  return 1;
}
static inline size_t CtTileOriginHash(const uint8_t bytes[32]) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < 32; ++i) h = (h ^ bytes[i]) * 16777619u;
  return h;
}
/* Any exhaustion invalidates the whole index: otherwise an unrecorded duplicate
 * could make a previously unique tile unsafe. Identical location is idempotent. */
static inline int CtTileOriginAdd(CtTileOrigin *m, const uint8_t bytes[32], uint32_t sheet, uint32_t block) {
  if (!m || m->invalid || !m->slots || !bytes) { if (m) m->invalid = 1; return 0; }
  size_t p = CtTileOriginHash(bytes) & (m->capacity - 1);
  for (size_t n = 0; n < m->capacity; ++n, p = (p + 1) & (m->capacity - 1)) {
    CtTileOriginSlot *s = &m->slots[p];
    if (!s->state) {
      memcpy(s->bytes, bytes, 32); s->sheet = sheet; s->block = block; s->state = 1; return 1;
    }
    if (!memcmp(s->bytes, bytes, 32)) {
      if (s->sheet != sheet || s->block != block) s->state = 2;
      return 1;
    }
  }
  m->invalid = 1; return 0;
}
/* 1 unique; 0 absent, ambiguous or invalid. Outputs unchanged on failure. */
static inline int CtTileOriginFind(const CtTileOrigin *m, const uint8_t bytes[32], uint32_t *sheet, uint32_t *block) {
  if (!m || m->invalid || !m->slots || !bytes || !sheet || !block) return 0;
  size_t p = CtTileOriginHash(bytes) & (m->capacity - 1);
  for (size_t n = 0; n < m->capacity; ++n, p = (p + 1) & (m->capacity - 1)) {
    const CtTileOriginSlot *s = &m->slots[p];
    if (!s->state) return 0;
    if (!memcmp(s->bytes, bytes, 32)) {
      if (s->state != 1) return 0;
      *sheet = s->sheet; *block = s->block; return 1;
    }
  }
  return 0;
}
/* Convert a known tile's display coordinates into sheet subpixels, accounting
 * for flip at subpixel precision, not just the enclosing 1x pixel. */
static inline int CtTileOriginXY(uint32_t block, unsigned columns, unsigned rows,
                                 unsigned factor, unsigned x, unsigned y,
                                 int hf, int vf, unsigned *u, unsigned *v) {
  if (!u || !v || !columns || columns > 4096 || !rows || rows > 4096 ||
      (factor != 2 && factor != 4) || block >= (uint32_t)columns * rows ||
      x >= 8 * factor || y >= 8 * factor || (hf != 0 && hf != 1) || (vf != 0 && vf != 1)) return 0;
  unsigned side = 8 * factor;
  *u = (block % columns) * side + (hf ? side - 1 - x : x);
  *v = (block / columns) * side + (vf ? side - 1 - y : y);
  return 1;
}
#endif
