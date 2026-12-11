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
static inline void CtTeJournalText(uint8_t *p,unsigned n,const char *s){
  if(!s)return;
  for(unsigned i=0;i+1<n && s[i];i++)p[i]=(s[i]>=32 && s[i]<=126)?(uint8_t)s[i]:' ';
}
static inline void CtTeJournalPacket(uint8_t out[CT_JOURNAL_SIZE],unsigned loc,const uint8_t *flags,const char *chapter,const char *era){
  memset(out,0,CT_JOURNAL_SIZE);memcpy(out,"TJR2",4);
  CtTeJournalWord(out+4,loc);CtTeJournalWord(out+8,flags?flags[0]:256);
  CtTeJournalWord(out+12,flags?512:0);
  CtTeJournalText(out+16,64,chapter);CtTeJournalText(out+80,32,era);
  if(flags)memcpy(out+112,flags,512);
}
#endif
