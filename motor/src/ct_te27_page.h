#ifndef CT_TE27_PAGE_H
#define CT_TE27_PAGE_H
#include <stddef.h>
#include <string.h>
/* Host buffer only. Caller must supply an independently reviewed context.
   Refuse automatic endings, pause controls, choices and insufficient space.
   Accept ASCII and the existing renderer's U+E0F4..E0FE glyph transport.
   Caller must prove font coverage; this is not a font mapping. */
static inline int CtTe27AppendPage(char *dst, size_t cap, size_t *len,
                                   const char *line, size_t n,
                                   int reviewed, int choice) {
  if (!dst || !len || !line || reviewed != 1 || choice != 0 ||
      !*len || *len >= cap || !n || n > 120 ||
      cap - *len <= 2 || n > cap - *len - 2 || dst[*len] != 0) return 0;
  for (size_t i=0;i<*len;i++) {
    unsigned char c=(unsigned char)dst[i];
    if (c==0 || c==3 || c==4) return 0;
  }
  if (dst[*len-1]=='\f' || dst[*len-1]=='\n') return 0;
  for (size_t i=0;i<n;i++) {
    unsigned char c=(unsigned char)line[i];
    if(c>=32&&c<=126)continue;
    if(c==0xEE&&i+2<n&&(unsigned char)line[i+1]==0x83&&
       (unsigned char)line[i+2]>=0xB4&&(unsigned char)line[i+2]<=0xBE){i+=2;continue;}
    return 0;
  }
  memmove(dst+*len+1,line,n);
  dst[*len]='\f';
  *len+=n+1;
  dst[*len]=0;
  return 1;
}
/* Convert Portuguese UTF-8 through an explicitly reviewed font map. The map
 * binds a Unicode codepoint to a real font slot F4..FE; never guess accents. */
typedef struct { unsigned codepoint,slot; } CtTe27Glyph;
static inline int CtTe27EncodePt(const char* text,size_t n,const CtTe27Glyph* map,size_t count,
    char* out,size_t cap,size_t* written){
  if(!text||!out||!written||!n||n>120||count>11||(count&&!map))return 0;
  for(size_t i=0;i<count;i++){
    if(map[i].codepoint<0xc0||map[i].codepoint>0xff||map[i].codepoint==0xd7||map[i].codepoint==0xf7||map[i].slot<0xf4||map[i].slot>0xfe)return 0;
    for(size_t j=0;j<i;j++)
      if(map[i].codepoint==map[j].codepoint||map[i].slot==map[j].slot)return 0;
  }
  char staged[121];size_t o=0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)text[i];
    if(c>=32&&c<=126){if(o>=120)return 0;staged[o++]=(char)c;continue;}
    if(c!=0xc3||i+1>=n)return 0;
    unsigned b=(unsigned char)text[++i];
    if(b<0x80||b>0xbf)return 0;
    unsigned cp=0xc0+b-0x80,slot=0;
    for(size_t j=0;j<count;j++)if(map[j].codepoint==cp)slot=map[j].slot;
    if(!slot||o>117)return 0;
    staged[o++]=(char)0xee;staged[o++]=(char)0x83;staged[o++]=(char)(slot-0x40);
  }
  if(o>=cap)return 0;
  staged[o]=0;memcpy(out,staged,o+1);*written=o;return 1;
}
#endif
