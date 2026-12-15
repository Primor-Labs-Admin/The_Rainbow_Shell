#ifndef CT_TE_BOOT_PICK_H
#define CT_TE_BOOT_PICK_H
#include "ct_te_r14.h"
/* A strict, session-local launch request. Never accept arbitrary paths. */
/* "estado": the pause's saved state (<battery>.estado, slot 0), separate from the nine games. */
#define CT_TE_BOOT_ESTADO (-3)
static inline int CtTeBootEstadoSlot(const char *s) {
  if (!s) return 0;
  if (!strcmp(s,"estado")) return 1;
  if (!strcmp(s,"estado2")) return 2;
  if (!strcmp(s,"estado3")) return 3;
  return 0;
}
static inline int CtTeBootPickParse(const char *s) {
  if (!s) return -2;
  if (!strcmp(s,"new")) return -1;
  if (CtTeBootEstadoSlot(s)) return CT_TE_BOOT_ESTADO;
  return s[0]>='1' && s[0]<='9' && !s[1] ? s[0]-'1' : -2;
}
static inline int CtTeBootPickMatches(const uint8_t *b,size_t n,int slot,const char *expected) {
  #if !defined(_WIN32) || defined(CT_WIN_POSIX)
  static const char hex[]="0123456789abcdef";
  uint8_t id[32]; char actual[65];
  if (!expected || strlen(expected)!=64 || slot<0 || !CtTeMapSlotIdentity(b,n,(unsigned)slot,id)) return 0;
  for (unsigned i=0;i<32;i++){actual[i*2]=hex[id[i]>>4];actual[i*2+1]=hex[id[i]&15];}
  actual[64]=0; return !strcmp(actual,expected);
  #else
  (void)b;(void)n;(void)slot;(void)expected;return 0;
  #endif
}
#endif
