#ifndef CT_TE27_GLYPHS_H
#define CT_TE27_GLYPHS_H
#include "ct_te27_page.h"
/* TE-27 R03: audited production map for CtTe27EncodePt. Same pairs as
 * narrativa/crono/glifos_ptbr.tsv and mods/fonte/mod.json "codes" (the map
 * tools/ctinsert.py already uses). Slots F4..FE hold the fonte mod's own art;
 * they are blank and 0 wide in the USA ROM, so this map is only valid with the
 * fonte mod (option acentos) applied. No slot for u-acute or any uppercase
 * accented letter: those are refused, never folded. */
static const CtTe27Glyph CT_TE27_GLYPHS_FONTE[11]={
  {0xE1,0xF4},{0xE0,0xF5},{0xE2,0xF6},{0xE3,0xF7},{0xE9,0xF8},{0xEA,0xF9},
  {0xED,0xFA},{0xF3,0xFB},{0xF4,0xFC},{0xF5,0xFD},{0xE7,0xFE}};
static inline int CtTe27EncodePtFonte(const char* text,size_t n,char* out,size_t cap,size_t* written){
  return CtTe27EncodePt(text,n,CT_TE27_GLYPHS_FONTE,
    sizeof CT_TE27_GLYPHS_FONTE/sizeof CT_TE27_GLYPHS_FONTE[0],out,cap,written);
}
#endif
