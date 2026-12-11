// assets.c -- see assets.h.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets.h"
#include "sprite_png.h"

static uint32_t rd32(const uint8_t* d) {
  return (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}

CtAssetsOverlayFn g_ctAssetsOverlay;

typedef struct { uint64_t key; uint32_t off, end; } AssetEntry;
static int cmpKey(const void* a,const void* b) {
  uint64_t x=((const AssetEntry*)a)->key,y=((const AssetEntry*)b)->key;
  return x<y?-1:x>y;
}
static int cmpOff(const void* a,const void* b) {
  uint32_t x=((const AssetEntry*)a)->off,y=((const AssetEntry*)b)->off;
  return x<y?-1:x>y;
}

// The optional pair has fixed dimensions and only valid one-byte VWF glyphs.
static int descValid(const uint8_t* p,uint32_t len,uint32_t id) {
  if (id>1) return 0;
  uint32_t rows=id ? CT_MENU_DESC_TECHS : CT_MENU_DESC_ITEMS;
  uint32_t w=id ? CT_MENU_DESC_TECH_WIDTH : CT_MENU_DESC_ITEM_WIDTH;
  if (len!=rows*w) return 0;
  for (uint32_t i=0;i<rows;++i) {
    int ended=0;
    for (uint32_t j=0;j<w;++j) {
      uint8_t v=p[i*w+j];
      if (!v) ended=1;
      else if (ended || !((v>=0x20 && v<=0x7e) || v==0xe2 || v==0xee ||
                 (v>=0xf0 && v<=0xf2) || (v>=0xf4 && v<=0xfe))) return 0;
    }
    if (!ended) return 0;
  }
  return 1;
}

int CtAssetsValidateVersion(const uint8_t* d,long n,uint32_t version) {
  if (!d || n<12 || n>536870912L || memcmp(d,"CTAS",4) || rd32(d+4)!=version) return 0;
  uint32_t count=rd32(d+8);
  uint64_t start=12+(uint64_t)count*16;
  if (!count || count>100000 || start>(uint64_t)n) return 0;
  AssetEntry* entries=(AssetEntry*)malloc((size_t)count*sizeof *entries);
  if (!entries) return 0;
  int valid=1, descMask=0;
  for (uint32_t i=0;i<count;++i) {
    const uint8_t* e=d+12+(size_t)i*16;
    uint32_t off=rd32(e+8),len=rd32(e+12);
    if (off<start || (uint64_t)off+len>(uint64_t)n) { valid=0; break; }
    if (rd32(e)==CT_ASSET_MENU_DESC) {
      uint32_t id=rd32(e+4);
      if (!descValid(d+off,len,id)) { valid=0;break; }
      descMask |= 1<<id;
    }
    entries[i]=(AssetEntry){((uint64_t)rd32(e)<<32)|rd32(e+4),off,off+len};
  }
  if (descMask!=0 && descMask!=3) valid=0;
  if (valid) {
    qsort(entries,count,sizeof *entries,cmpKey);
    for (uint32_t i=1;i<count;++i) if (entries[i-1].key==entries[i].key) {valid=0;break;}
  }
  if (valid) {
    qsort(entries,count,sizeof *entries,cmpOff);
    uint32_t end=0;
    for (uint32_t i=0;i<count;++i) {
      if (entries[i].off==entries[i].end) continue;
      if (entries[i].off<end) {valid=0;break;}
      end=entries[i].end;
    }
  }
  free(entries);
  return valid;
}

int CtAssetsValidate(const uint8_t* d,long n) { return CtAssetsValidateVersion(d,n,3); }

int CtAssetsOpen(CtAssets* a, const char* path) {
  if (!a || !path) return 0;
  memset(a,0,sizeof *a);
  FILE* f = fopen(path, "rb");
  if (!f) return 0;
  if (fseek(f,0,SEEK_END)) { fclose(f); return 0; }
  long n = ftell(f);
  if (n<12 || n>536870912L || fseek(f,0,SEEK_SET)) { fclose(f); return 0; }
  uint8_t* d = (uint8_t*)malloc((size_t)n);
  if (!d || fread(d,1,(size_t)n,f)!=(size_t)n) { fclose(f);free(d);return 0; }
  fclose(f);
  if (!CtAssetsValidate(d,n)) { free(d);return 0; }
  if (g_ctAssetsOverlay && g_ctAssetsOverlay(&d,&n,path)<0) { free(d);return 0; }
  if (!CtAssetsValidate(d,n)) { free(d);return 0; }
  a->data=d; a->len=(int)n; a->version=rd32(d+4); a->count=rd32(d+8);
  if (CtSpritesOverlay(a,path)<0 || !CtAssetsValidate(a->data,a->len)) { CtAssetsClose(a);return 0; }
  return 1;
}

const uint8_t* CtAssetGet(const CtAssets* a, uint32_t type, uint32_t id, uint32_t* outLen) {
  const uint8_t* dir = a->data + 12;
  for (uint32_t i = 0; i < a->count; i++) {
    const uint8_t* e = dir + (size_t)i * 16;
    if (rd32(e) == type && rd32(e + 4) == id) {
      uint32_t off = rd32(e + 8), len = rd32(e + 12);
      if (outLen) *outLen = len;
      return a->data + off;
    }
  }
  return NULL;
}

const char* CtAssetString(const CtAssets* a, uint32_t type, uint32_t id, int index, int* outLen) {
  uint32_t blen;
  const uint8_t* b = CtAssetGet(a, type, id, &blen);
  if (!b || blen < 2) return NULL;
  const uint8_t* end = b + blen;
  int count = b[0] | (b[1] << 8);
  if (index < 0 || index >= count) return NULL;
  const uint8_t* p = b + 2;
  for (int i = 0; i < index; i++) {               // skip earlier strings, never past the blob
    if (end - p < 2) return NULL;
    int skip = p[0] | (p[1] << 8);
    if (end-p-2 < skip) return NULL;
    p += 2 + skip;
  }
  if (end - p < 2) return NULL;
  int l = p[0] | (p[1] << 8);
  if (end-p-2 < l) return NULL;
  if (outLen) *outLen = l;
  return (const char*)(p + 2);
}

void CtAssetsClose(CtAssets* a) {
  free((void*)a->data);
  a->data = NULL;
}

int CtAssetsRomFree(const CtAssets* a) {
  for (uint32_t k = 0; a && a->data && k < a->count; k++) {
    const uint8_t* e = a->data + 12 + (size_t)k * 16;
    if ((uint32_t)(e[0] | e[1] << 8 | e[2] << 16 | (uint32_t)e[3] << 24) == CT_ASSET_TABLE) return 1;
  }
  return 0;
}
int CtAssetsFileRomFree(const char* path) {
  CtAssets a;
  if (!CtAssetsOpen(&a, path)) return 0;
  int r = CtAssetsRomFree(&a);
  CtAssetsClose(&a);
  return r;
}
