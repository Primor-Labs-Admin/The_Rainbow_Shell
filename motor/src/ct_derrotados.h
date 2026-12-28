#ifndef CT_DERROTADOS_H
#define CT_DERROTADOS_H
/* The enemies the player has beaten at least once, kept per saved game (docs/BARRA_INIMIGO.md). Never edits a battery.
 *
 * File: "<saves folder>/inimigos_derrotados.bin", one for every save:
 * "TRSDERR1" + count (u32 LE) + count records + CRC32 of all that (LE). A record is 32 bytes of save identity and 32 of
 * list, one bit per enemy id; the newest is last. The identity is the SHA-256 of the save's own bytes
 * (CtTeMapSlotIdentity), so the list follows the save wherever its bytes go: another slot, a restored backup, the
 * pause's save, a checkpoint. A save made elsewhere has no record and starts with an empty list.
 *
 * A file that does not check is moved to ".invalido" (never over another one) before a new one is written. */
#include "ct_te_r14.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_DERR_BITS 32
#define CT_DERR_REC (32 + CT_DERR_BITS)
#define CT_DERR_MAX 4096                        /* saves remembered: past it the oldest goes */
static inline int CtDerrPath(const char* battery, char* out, size_t cap) {
  if (!battery || !CT_PATH_IS_ABS(battery) || !out) return 0;
  const char* s = strrchr(battery, '/');
#ifdef _WIN32
  const char* b = strrchr(battery, '\\'); if (b && (!s || b > s)) s = b;
#endif
  if (!s) return 0;
  int n = snprintf(out, cap, "%.*s/inimigos_derrotados.bin", (int)(s - battery), battery);
  return n > 0 && (size_t)n < cap;
}
/* The records of the file, in *recs (malloc'd, with room for one more). Their count; 0 = no file; -1 = damaged. */
static inline int CtDerrRead(const char* path, uint8_t** recs) {
  struct stat st;
  *recs = NULL;
  if (lstat(path, &st)) { if (errno != ENOENT) return -1; *recs = malloc(CT_DERR_REC); return *recs ? 0 : -1; }
  if (!S_ISREG(st.st_mode) || st.st_size < 16 || st.st_size > 16 + (off_t)CT_DERR_MAX * CT_DERR_REC ||
      (st.st_size - 16) % CT_DERR_REC) return -1;
  size_t n = (size_t)st.st_size;
  uint8_t* b = malloc(n + CT_DERR_REC);
  if (!b) return -1;
  uint32_t count = (uint32_t)((n - 16) / CT_DERR_REC), got = 0, crc = 0;
  int ok = CtSramRead(path, b, n) == 1 && !memcmp(b, "TRSDERR1", 8);
  for (int i = 0; ok && i < 4; i++) { got |= (uint32_t)b[8 + i] << (8 * i); crc |= (uint32_t)b[n - 4 + i] << (8 * i); }
  if (!ok || got != count || CtTeHistoryCRC(b, n - 4) != crc) { free(b); return -1; }
  memmove(b, b + 12, (size_t)count * CT_DERR_REC);
  *recs = b;
  return (int)count;
}
/* The list of the save with this identity. 1 = found, 0 = none (all clear), -1 = damaged file (all clear). */
static inline int CtDerrLoad(const char* battery, const uint8_t id[32], uint8_t bits[CT_DERR_BITS]) {
  char path[4096]; uint8_t* r; int found = 0;
  memset(bits, 0, CT_DERR_BITS);
  if (!CtDerrPath(battery, path, sizeof path)) return -1;
  int n = CtDerrRead(path, &r);
  for (int i = n - 1; i >= 0 && !found; i--)
    if (!memcmp(r + i * CT_DERR_REC, id, 32)) { memcpy(bits, r + i * CT_DERR_REC + 32, CT_DERR_BITS); found = 1; }
  free(r);
  return n < 0 ? -1 : found;
}
static inline int CtDerrStore(const char* battery, const uint8_t id[32], const uint8_t bits[CT_DERR_BITS]) {
  char path[4096], bad[4096]; uint8_t* r; struct stat st;
  if (!CtDerrPath(battery, path, sizeof path)) return 0;
  int n = CtDerrRead(path, &r);
  if (n < 0) {
    int k = snprintf(bad, sizeof bad, "%s.invalido", path);
    if (k < 0 || k >= (int)sizeof bad || !lstat(bad, &st) || rename(path, bad)) return 0;
    n = CtDerrRead(path, &r);
    if (n < 0) return 0;
  }
  for (int i = 0; i < n; i++)
    if (!memcmp(r + i * CT_DERR_REC, id, 32)) { memmove(r + i * CT_DERR_REC, r + (i + 1) * CT_DERR_REC, (size_t)(n - i - 1) * CT_DERR_REC); n--; break; }
  if (n >= CT_DERR_MAX) { n = CT_DERR_MAX - 1; memmove(r, r + CT_DERR_REC, (size_t)n * CT_DERR_REC); }
  memcpy(r + n * CT_DERR_REC, id, 32); memcpy(r + n * CT_DERR_REC + 32, bits, CT_DERR_BITS); n++;
  size_t len = 16 + (size_t)n * CT_DERR_REC;
  uint8_t* b = malloc(len); int ok = 0;
  if (b) {
    memcpy(b, "TRSDERR1", 8);
    for (int i = 0; i < 4; i++) b[8 + i] = (uint8_t)((uint32_t)n >> (8 * i));
    memcpy(b + 12, r, (size_t)n * CT_DERR_REC);
    uint32_t crc = CtTeHistoryCRC(b, len - 4);
    for (int i = 0; i < 4; i++) b[len - 4 + i] = (uint8_t)(crc >> (8 * i));
    ok = CtSramReplace(path, b, len);
  }
  free(b); free(r);
  return ok;
}
#endif
#endif
