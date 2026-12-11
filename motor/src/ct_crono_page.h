#ifndef CT_CRONO_PAGE_H
#define CT_CRONO_PAGE_H
#include "ct_crono_catalog.h"
/* Only the appended host page uses Latin-1 bytes. Original strings keep
 * their existing CT byte encoding. Never send these bytes to the pixel font. */
static inline int CtCronoStagePage(const char *text,char *out,size_t cap,size_t *written){
  static const char speaker[]="Crono: ";
  if(!text||!out||!written)return 0;
  size_t n=0;while(n<=CT_CRONO_TEXT&&text[n])n++;
  if(!CtCronoText(text,n))return 0;
  char page[CT_CRONO_TEXT+sizeof speaker];size_t len=sizeof speaker-1;
  memcpy(page,speaker,len);
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)text[i];
    if(c==0xc3)c=0xc0+(unsigned char)text[++i]-0x80;
    page[len++]=(char)c;
  }
  if(len>=cap)return 0;
  page[len]=0;memcpy(out,page,len+1);*written=len;return 1;
}
static inline int CtCronoAppendStaged(char *base,size_t cap,size_t *len,const char *page,size_t n){
  if(!base||!len||!page||!*len||*len>=cap||base[*len]||!n||n>CT_CRONO_TEXT+7||cap-*len<=n+1)return 0;
  for(size_t i=0;i<*len;i++){
    unsigned c=(unsigned char)base[i];
    if(c<32&&c!='\n'&&c!='\f'&&c!=2)return 0;
  }
  if(base[*len-1]=='\n'||base[*len-1]=='\f')return 0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)page[i];
    if(!((c>=32&&c<=126)||(c>=0xc0&&c!=0xd7&&c!=0xf7)))return 0;
  }
  memmove(base+*len+1,page,n);base[*len]='\f';*len+=n+1;base[*len]=0;return 1;
}
static inline int CtCronoDecodePage(const char *s,size_t n,char *out,size_t cap){
  if(!s||!out||cap==0||n>(cap-1)/2)return 0;
  size_t o=0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)s[i];
    if(c>=32&&c<=126)out[o++]=(char)c;
    else if(c>=0xc0&&c!=0xd7&&c!=0xf7){out[o++]=(char)0xc3;out[o++]=(char)(0x80+c-0xc0);}
    else {out[0]=0;return 0;}
  }
  out[o]=0;return 1;
}
#endif
