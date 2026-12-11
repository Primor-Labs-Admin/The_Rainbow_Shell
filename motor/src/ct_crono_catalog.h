#ifndef CT_CRONO_CATALOG_H
#define CT_CRONO_CATALOG_H
#include "ct_te27_context.h"
#include <string.h>
/* TRSCRONO/1: reviewed, unique, one-shot anchors only. Host presentation data.
 * The SHA-256 is provenance metadata; live matching uses the existing FNV key.
 * No catalog is trusted to prove an event's reachability or uniqueness. */
#define CT_CRONO_MAX 128
#define CT_CRONO_TEXT 120
#define CT_CRONO_CATALOG_BYTES 65536
typedef struct {
  CtTe27Key key;
  char sha256[65], id[5], text[CT_CRONO_TEXT+1];
} CtCronoLine;
typedef struct { size_t count; CtCronoLine lines[CT_CRONO_MAX]; } CtCronoCatalog;
static inline int CtCronoHex(const char *s,size_t n,uint64_t *out){
  uint64_t v=0; if(!s||!n||n>16||!out)return 0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)s[i],d;
    if(c>='0'&&c<='9')d=c-'0';else if(c>='a'&&c<='f')d=c-'a'+10;else return 0;
    v=(v<<4)|d;
  }
  *out=v;return 1;
}
static inline int CtCronoNumber(const char *s,size_t n,int max,int *out){
  unsigned v=0;if(!s||!n||n>10||!out||max<0)return 0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)s[i];if(c<'0'||c>'9')return 0;
    unsigned d=c-'0';if(d>(unsigned)max||v>((unsigned)max-d)/10)return 0;
    v=v*10+d;
  }
  *out=(int)v;return 1;
}
/* Printable ASCII and Latin-1 letters used in PT-BR; no control sequences,
 * NBSP, bidi controls, markup or private-use glyph transport. */
static inline int CtCronoText(const char *s,size_t n){
  if(!s||!n||n>CT_CRONO_TEXT||s[0]==' '||s[n-1]==' ')return 0;
  for(size_t i=0;i<n;i++){
    unsigned c=(unsigned char)s[i];
    if(c>=32&&c<=126)continue;
    if(c!=0xc3||i+1>=n)return 0;
    c=(unsigned char)s[++i];if(c<0x80||c>0xbf||c==0x97||c==0xb7)return 0;
  }
  return 1;
}
static inline int CtCronoCatalogRead(CtCronoCatalog *out,const char *data,size_t n){
  static const char magic[]="TRSCRONO/1\n";
  if(!out||!data||n<sizeof magic-1||n>CT_CRONO_CATALOG_BYTES||memcmp(data,magic,sizeof magic-1))return 0;
  CtCronoCatalog stage={0};size_t pos=sizeof magic-1;
  while(pos<n){
    if(stage.count>=CT_CRONO_MAX)return 0;
    const char *col[12];size_t len[12];
    for(unsigned c=0;c<12;c++){
      size_t start=pos;char sep=c==11?'\n':'\t';
      while(pos<n&&data[pos]!=sep){if(data[pos]=='\n'||data[pos]=='\t'||data[pos]=='\0')return 0;pos++;}
      if(pos==n||pos==start)return 0;
      col[c]=data+start;len[c]=pos-start;pos++;
    }
    CtCronoLine *a=&stage.lines[stage.count];CtTe27Key *k=&a->key;
    if(len[0]!=16||!CtCronoHex(col[0],len[0],&k->fingerprint)||!k->fingerprint||
       !CtCronoNumber(col[1],len[1],1048576,&k->length)||
       !CtCronoNumber(col[2],len[2],511,&k->loc)||!CtCronoNumber(col[3],len[3],63,&k->obj)||
       !CtCronoNumber(col[4],len[4],1048575,&k->pc)||!CtCronoNumber(col[5],len[5],255,&k->op)||
       !CtCronoNumber(col[6],len[6],0x7fffff,&k->table)||!CtCronoNumber(col[7],len[7],255,&k->index)||
       !CtCronoNumber(col[8],len[8],255,&k->story)||!CtTe27ContextMatches(k,k,1,1,0)||
       len[9]!=64||len[10]!=4||col[10][0]!='C'||!CtCronoText(col[11],len[11]))return 0;
    uint64_t part,any=0;for(unsigned j=0;j<4;j++){if(!CtCronoHex(col[9]+j*16,16,&part))return 0;any|=part;}
    int id;if(!any||!CtCronoNumber(col[10]+1,3,999,&id)||!id)return 0;
    memcpy(a->sha256,col[9],64);memcpy(a->id,col[10],4);memcpy(a->text,col[11],len[11]);
    for(size_t j=0;j<stage.count;j++)if(CtTe27ContextMatches(k,&stage.lines[j].key,1,1,0)||!strcmp(a->id,stage.lines[j].id))return 0;
    stage.count++;
  }
  *out=stage;return 1;
}
static inline const char *CtCronoFind(const CtCronoCatalog *cat,const CtTe27Key *key,int enabled,int ui,int party,int visible,int choice){
  if(!cat||cat->count>CT_CRONO_MAX||enabled!=1||ui!=1)return NULL;
  for(size_t i=0;i<cat->count;i++)if(CtTe27ContextMatches(key,&cat->lines[i].key,party,visible,choice))return cat->lines[i].text;
  return NULL;
}
#endif
