#ifndef CT_TE_JOURNAL_H
#define CT_TE_JOURNAL_H
/* TE-15: read-only transient observation. Narrative rules live outside C.
 * Never write SRAM, infer progress by visit, or retain unlocks across loads. */
#include <stdint.h>
#include <string.h>
#define CT_JOURNAL_SIZE 624
static inline int CtTeJournalReady(int phase,int screen,int bri,int wait,int enter,int special){
  return phase==2 && screen==0 && bri==15 && !wait && !enter && !special;
}
static inline void CtTeJournalWord(uint8_t *p,unsigned v){for(int i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
/* ASCII as before; bytes >= 0x80 are UTF-8 (the chapter and era names in the player's language: "Além das Ruínas",
 * "Pré-história") and pass through, a name cut by the field is cut between characters. */
static inline void CtTeJournalText(uint8_t *p,unsigned n,const char *s){
  if(!s||!n)return;
  unsigned i=0;
  for(;i+1<n && s[i];i++){unsigned char c=(unsigned char)s[i];p[i]=(c>=32 && c!=127)?c:' ';}
  if(s[i])while(i>0 && ((unsigned char)s[i]&0xC0)==0x80){i--;p[i]=0;}
}
static inline void CtTeJournalPacket(uint8_t out[CT_JOURNAL_SIZE],unsigned loc,const uint8_t *flags,const char *chapter,const char *era){
  memset(out,0,CT_JOURNAL_SIZE);memcpy(out,"TJR2",4);
  CtTeJournalWord(out+4,loc);CtTeJournalWord(out+8,flags?flags[0]:256);
  CtTeJournalWord(out+12,flags?512:0);
  CtTeJournalText(out+16,64,chapter);CtTeJournalText(out+80,32,era);
  if(flags)memcpy(out+112,flags,512);
}
#endif
