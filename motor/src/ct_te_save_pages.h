#ifndef CT_TE_SAVE_PAGES_H
#define CT_TE_SAVE_PAGES_H
#include <stdio.h>
#include <stdint.h>
#include <string.h>
/* Preserve the original 8 KiB cartridge image exactly. Pages two and three
 * are independent images; never fold or resize the existing battery. */
static inline int CtTeSavePagePath(const char *base, int page, char *out, size_t cap) {
  if (!base || !*base || !out || !cap || page < 0 || page > 2) return 0;
  int n = page ? snprintf(out,cap,"%s.page%d",base,page+1) : snprintf(out,cap,"%s",base);
  return n >= 0 && (size_t)n < cap;
}
static inline int CtTeSaveGlobalSlot(int page,int slot) {
  return page>=0 && page<3 && slot>=0 && slot<3 ? page*3+slot+1 : 0;
}
#endif
