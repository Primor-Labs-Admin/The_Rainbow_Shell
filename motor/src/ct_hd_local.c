#define _POSIX_C_SOURCE 200809L
#include "ct_hd_local.h"
#include "assets.h"
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <dirent.h>
#include <openssl/sha.h>

struct CtHdLocal {
  CtHdIndex index;
  CtHdAtlas* atlases;
  size_t count;
  uint8_t* index_bytes;
};
static int atlas_name(const char* s) {
  if (!s) return 0;
  size_t i=0;
  while(i<64 && ((s[i]>='a' && s[i]<='z') ||
        (s[i]>='A' && s[i]<='Z') || (s[i]>='0' && s[i]<='9') ||
        s[i]=='_' || s[i]=='-')) ++i;
  return i && !strcmp(s+i,".rgba");
}
/* Read and hash the exact owned bytes, never reopen the path after checking.
 * O_NONBLOCK prevents FIFO hangs before fstat; only regular files accepted. */
static uint8_t* read_verified(int dirfd,const char* name,size_t min,size_t max,
    const uint8_t hash[32],size_t* len) {
  *len=0;
  int fd=openat(dirfd,name,O_RDONLY|O_CLOEXEC|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0) return NULL;
  struct stat st;
  uint8_t* p=NULL;
  if(fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size<0 ||
     (uintmax_t)st.st_size<min || (uintmax_t)st.st_size>max) goto fail;
  size_t n=(size_t)st.st_size, off=0;
  p=malloc(n);
  if(!p) goto fail;
  while(off<n) {
    ssize_t z=read(fd,p+off,n-off);
    if(z<0 && errno==EINTR) continue;
    if(z<=0) goto fail;
    off+=(size_t)z;
  }
  uint8_t extra,digest[32];
  ssize_t z;
  do { z=read(fd,&extra,1); } while(z<0 && errno==EINTR);
  if(z!=0 || !SHA256(p,n,digest) || memcmp(digest,hash,32)) goto fail;
  close(fd);*len=n;return p;
fail:
  close(fd);free(p);return NULL;
}
void CtHdLocalClose(CtHdLocal* l) {
  if(!l) return;
  if(l->atlases) for(size_t i=0;i<l->count;++i) free((void*)l->atlases[i].rgba);
  free(l->atlases);free(l->index_bytes);free(l);
}
CtHdLocal* CtHdLocalOpen(int dirfd,unsigned k,const uint8_t hash[32],
    const CtHdLocalAtlasSpec* specs,size_t count) {
  struct stat st;
  if(dirfd<0 || fstat(dirfd,&st) || !S_ISDIR(st.st_mode) || !hash ||
     !specs || !count || count>1024 || (k!=2 && k!=4)) return NULL;
  size_t total=0;
  for(size_t i=0;i<count;++i) {
    const CtHdLocalAtlasSpec* a=specs+i;
    size_t bytes;
    if(!atlas_name(a->name) || a->w>8192 || a->h>8192 ||
       a->w%k || a->h%k || !CtHdSize(a->w,a->h,4,&bytes) ||
       bytes>128u*1024u*1024u-total) return NULL;
    for(size_t j=0;j<i;++j) if(!strcmp(a->name,specs[j].name)) return NULL;
    total+=bytes;
  }
  CtHdLocal* l=calloc(1,sizeof *l);
  if(!l) return NULL;
  l->count=count;
  l->atlases=calloc(count,sizeof *l->atlases);
  if(!l->atlases) goto fail;
  size_t n;
  l->index_bytes=read_verified(dirfd,"index.ctix",CT_HD_INDEX_HEADER,
      CT_HD_INDEX_HEADER+(size_t)CT_HD_INDEX_MAX*CT_HD_INDEX_RECORD,hash,&n);
  if(!l->index_bytes || memcmp(l->index_bytes,"CTIX",4) ||
      CtHdRead32(l->index_bytes+4)!=1 || CtHdRead32(l->index_bytes+8)!=k ||
      CtHdRead32(l->index_bytes+16)!=count ||
      !CtHdRead32(l->index_bytes+12) || CtHdRead32(l->index_bytes+12)>CT_HD_INDEX_MAX ||
      n!=CT_HD_INDEX_HEADER+(size_t)CtHdRead32(l->index_bytes+12)*CT_HD_INDEX_RECORD) goto fail;
  for(size_t i=0;i<count;++i) {
    const CtHdLocalAtlasSpec* a=specs+i;
    size_t bytes,got;
    if(!CtHdSize(a->w,a->h,4,&bytes)) goto fail;
    uint8_t* p=read_verified(dirfd,a->name,bytes,bytes,a->sha256,&got);
    if(!p) goto fail;
    l->atlases[i]=(CtHdAtlas){p,got,a->w,a->h};
  }
  if(!CtHdIndexOpen(&l->index,l->index_bytes,n,l->atlases,count)) goto fail;
  return l;
fail:
  CtHdLocalClose(l);return NULL;
}
CtHdRenderResult CtHdLocalRender(const CtHdLocal* l,
    const CtHdProofSnapshot* proof,const CtMotFrame* cur,const CtMotFrame* prev,
    const uint8_t* fb,const uint8_t* baseline,size_t baseline_bytes,unsigned k,
    CtFieldNativeCapture* capture,uint8_t* captured,size_t captured_bytes,
    CtHdNativeBinding* bindings,size_t binding_count,uint8_t* out,size_t out_bytes) {
  return CtHdRenderAudited(proof,cur,prev,fb,baseline,baseline_bytes,k,
    l?&l->index:NULL,l?l->atlases:NULL,l?l->count:0,capture,captured,captured_bytes,
    bindings,binding_count,out,out_bytes);
}

/* The installed manifest is an ASCII schema with only literal names, strings
 * and unsigned integers. No generic JSON execution or implicit conversions.
 * Reject escapes (not emitted by the canonical producer), duplicate keys,
 * extra keys, invalid whitespace, trailing bytes and non-integer numbers. */
typedef struct { const uint8_t* p,*end; } HdJson;
typedef struct {
  unsigned factor;
  uint8_t index_hash[32];
  size_t count;
  CtHdLocalAtlasSpec spec[1024];
  char names[1024][70];
} HdManifest;
static void ws(HdJson* j) {
  while(j->p<j->end && (*j->p==' ' || *j->p=='\t' || *j->p=='\r' || *j->p=='\n')) ++j->p;
}
static int take(HdJson* j,unsigned c) {
  ws(j);if(j->p==j->end || *j->p!=c) return 0;
  ++j->p;return 1;
}
static int string(HdJson* j,char* s,size_t cap) {
  if(!take(j,'"')) return 0;
  size_t n=0;
  while(j->p<j->end && *j->p!='"') {
    unsigned c=*j->p++;
    if(c<32 || c>126 || c=='\\' || n+1>=cap) return 0;
    s[n++]=(char)c;
  }
  if(j->p==j->end) return 0;
  ++j->p;s[n]=0;return 1;
}
static int literal(HdJson* j,const char* expected) {
  char s[70];return string(j,s,sizeof s) && !strcmp(s,expected);
}
static int integer(HdJson* j,unsigned* out) {
  ws(j);if(j->p==j->end || *j->p<'1' || *j->p>'9') return 0;
  unsigned n=0;
  while(j->p<j->end && *j->p>='0' && *j->p<='9') {
    n=n*10+*j->p++-'0';if(n>8192) return 0;
  }
  *out=n;return 1;
}
static int nibble(char c) {
  if(c>='0' && c<='9') return c-'0';
  if(c>='a' && c<='f') return c-'a'+10;
  return -1;
}
static int digest(HdJson* j,uint8_t out[32]) {
  char s[65];
  if(!string(j,s,sizeof s) || strlen(s)!=64) return 0;
  for(unsigned i=0;i<32;++i) {
    int a=nibble(s[2*i]),b=nibble(s[2*i+1]);
    if(a<0 || b<0) return 0;
    out[i]=(uint8_t)(16*a+b);
  }
  return 1;
}
/* Returns 1 for a fresh recognized key, with a bit chosen by schema order. */
static int key(HdJson* j,const char* const* keys,unsigned n,unsigned* seen,unsigned* id) {
  char s[32];
  if(!string(j,s,sizeof s) || !take(j,':')) return 0;
  for(unsigned i=0;i<n;++i) if(!strcmp(s,keys[i])) {
    if(*seen&(1u<<i)) return 0;
    *seen|=1u<<i;*id=i;return 1;
  }
  return 0;
}
static int parse_index(HdJson* j,HdManifest* m) {
  static const char* const keys[]={"file","sha256"};
  unsigned seen=0,id;
  if(!take(j,'{')) return 0;
  for(;;) {
    if(!key(j,keys,2,&seen,&id) ||
       !(id==0?literal(j,"index.ctix"):digest(j,m->index_hash))) return 0;
    if(take(j,'}')) return seen==3;
    if(!take(j,',')) return 0;
  }
}
static int parse_atlas(HdJson* j,HdManifest* m) {
  static const char* const keys[]={"file","width","height","sha256"};
  if(m->count>=1024 || !take(j,'{')) return 0;
  size_t i=m->count;
  CtHdLocalAtlasSpec* a=&m->spec[i];
  unsigned seen=0,id;
  for(;;) {
    if(!key(j,keys,4,&seen,&id)) return 0;
    switch(id) {
      case 0: if(!string(j,m->names[i],sizeof m->names[i]) || !atlas_name(m->names[i])) return 0;break;
      case 1: if(!integer(j,&a->w)) return 0;break;
      case 2: if(!integer(j,&a->h)) return 0;break;
      case 3: if(!digest(j,a->sha256)) return 0;break;
    }
    if(take(j,'}')) break;
    if(!take(j,',')) return 0;
  }
  if(seen!=15) return 0;
  for(size_t q=0;q<i;++q) if(!strcmp(m->names[q],m->names[i])) return 0;
  a->name=m->names[i];++m->count;return 1;
}
static int parse_atlases(HdJson* j,HdManifest* m) {
  if(!take(j,'[')) return 0;
  do {
    if(!parse_atlas(j,m)) return 0;
    if(take(j,']')) return 1;
  } while(take(j,','));
  return 0;
}
static int parse_manifest(const uint8_t* p,size_t n,HdManifest* m) {
  static const char* const keys[]={"format","authorization","factor","index","atlases"};
  HdJson j={p,p+n};
  unsigned seen=0,id;
  if(!take(&j,'{')) return 0;
  for(;;) {
    if(!key(&j,keys,5,&seen,&id)) return 0;
    switch(id) {
      case 0: if(!literal(&j,"trs-hd/1")) return 0;break;
      case 1: if(!literal(&j,"none")) return 0;break;
      case 2: if(!integer(&j,&m->factor) || (m->factor!=2 && m->factor!=4)) return 0;break;
      case 3: if(!parse_index(&j,m)) return 0;break;
      case 4: if(!parse_atlases(&j,m)) return 0;break;
    }
    if(take(&j,'}')) break;
    if(!take(&j,',')) return 0;
  }
  ws(&j);return seen==31 && j.p==j.end;
}
static int mod_id_ok(const char* s) {
  if(!s) return 0;
  size_t n=0;
  for(;s[n];++n) if(n>=40 || !((s[n]>='a'&&s[n]<='z') ||
       (s[n]>='0'&&s[n]<='9') || s[n]=='_')) return 0;
  return n!=0;
}
/* The caller owns anchor and establishes trust before it. Each component
 * after anchor is opened relative to the preceding descriptor. */
static int open_root(int anchor,const char* root) {
  if(anchor<0 || !root || !*root || strlen(root)>4096) return -1;
  int fd=openat(anchor,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
  if(fd<0) return -1;
  const char* p=root;
  for(;;) {
    const char* slash=strchr(p,'/');
    size_t n=slash?(size_t)(slash-p):strlen(p);
    char part[256];
    if(!n || n>=sizeof part || (n==1 && p[0]=='.') ||
       (n==2 && p[0]=='.' && p[1]=='.')) {close(fd);return -1;}
    memcpy(part,p,n);part[n]=0;
    int next=openat(fd,part,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
    close(fd);if(next<0) return -1;fd=next;
    if(!slash) return fd;
    p=slash+1;
  }
}
static int exact_members(int fd,const HdManifest* m) {
  int copy=openat(fd,".",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
  if(copy<0) return 0;
  DIR* d=fdopendir(copy);if(!d) {close(copy);return 0;}
  size_t count=0;int ok=1;
  for(;;) {
    errno=0;struct dirent* e=readdir(d);
    if(!e) {if(errno) ok=0;break;}
    const char* name=e->d_name;
    if(!strcmp(name,".") || !strcmp(name,"..")) continue;
    int known=!strcmp(name,"manifest.json") || !strcmp(name,"index.ctix");
    for(size_t i=0;!known && i<m->count;++i) known=!strcmp(name,m->names[i]);
    struct stat st;
    if(!known || fstatat(fd,name,&st,AT_SYMLINK_NOFOLLOW) ||
       !S_ISREG(st.st_mode) || ++count>m->count+2) {ok=0;break;}
  }
  closedir(d);return ok && count==m->count+2;
}
struct CtHdSession { CtHdLocal* local; uint64_t epoch,last_loaded; };
CtHdSession* CtHdSessionNew(void) {return calloc(1,sizeof(CtHdSession));}
void CtHdSessionRevoke(CtHdSession* s) {
  if(s) {CtHdLocalClose(s->local);s->local=NULL;s->epoch=0;}
}
void CtHdSessionFree(CtHdSession* s) {CtHdSessionRevoke(s);free(s);}
int CtHdSessionLoad(CtHdSession* s,int anchor,const char* root,
    const char* mod_id,const uint8_t hash[32],uint64_t epoch) {
  if(!s) return 0;
  CtHdSessionRevoke(s);
  if(!epoch || epoch<=s->last_loaded || !hash || !mod_id_ok(mod_id)) return 0;
  int r=open_root(anchor,root);if(r<0) return 0;
  int mod=openat(r,mod_id,O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
  close(r);if(mod<0) return 0;
  int hd=openat(mod,"hd",O_RDONLY|O_DIRECTORY|O_CLOEXEC|O_NOFOLLOW);
  close(mod);if(hd<0) return 0;
  size_t n;
  uint8_t* bytes=read_verified(hd,"manifest.json",1,512u*1024u,hash,&n);
  HdManifest* m=calloc(1,sizeof *m);
  if(bytes && m && parse_manifest(bytes,n,m) && exact_members(hd,m)) {
    s->local=CtHdLocalOpen(hd,m->factor,m->index_hash,m->spec,m->count);
    if(s->local && !exact_members(hd,m)) CtHdSessionRevoke(s);
    if(s->local) s->last_loaded=s->epoch=epoch;
  }
  free(m);free(bytes);close(hd);
  return s->local!=NULL;
}
CtHdRenderResult CtHdSessionRender(CtHdSession* s,uint64_t epoch,
    const CtHdProofSnapshot* proof,const CtMotFrame* cur,const CtMotFrame* prev,
    const uint8_t* fb,const uint8_t* baseline,size_t baseline_bytes,unsigned k,
    CtFieldNativeCapture* capture,uint8_t* captured,size_t captured_bytes,
    CtHdNativeBinding* bindings,size_t binding_count,uint8_t* out,size_t out_bytes) {
  if(s && (!epoch || epoch!=s->epoch)) CtHdSessionRevoke(s);
  return CtHdLocalRender(s?s->local:NULL,proof,cur,prev,fb,baseline,baseline_bytes,k,
      capture,captured,captured_bytes,bindings,binding_count,out,out_bytes);
}

/* Independent original source: bypass CtAssetsOpen (it applies overlays).
 * Keep private bytes from the exact expected digest, validate CTAS v3 once.
 * A BUS tile must be contained by one unambiguous table; a partial overlap
 * also refuses, rather than stitching across sources or trusting equality. */
struct CtHdOriginal { CtAssets as; };
CtHdOriginal* CtHdOriginalOpen(int datafd,size_t size,const uint8_t hash[32]) {
  struct stat st;
  if(datafd<0 || fstat(datafd,&st) || !S_ISDIR(st.st_mode) ||
     !hash || size<12 || size>536870912u) return NULL;
  size_t n;
  uint8_t* bytes=read_verified(datafd,"ct_assets.dat",size,size,hash,&n);
  if(!bytes) return NULL;
  if(!CtAssetsValidate(bytes,(long)n)) {free(bytes);return NULL;}
  CtHdOriginal* s=calloc(1,sizeof *s);
  if(!s) {free(bytes);return NULL;}
  s->as=(CtAssets){bytes,(int)n,3,CtHdRead32(bytes+8)};
  return s;
}
void CtHdOriginalClose(CtHdOriginal* s) {
  if(s) {free((void*)s->as.data);free(s);}
}
int CtHdOriginalRead(void* ctx,const CtOriginTile* t,uint8_t out[32]) {
  if(!ctx || !t || !out || t->flip>1) return 0;
  const CtHdOriginal* s=ctx;
  const CtAssets* a=&s->as;
  if(t->kind==CT_ORIGIN_PACKET) {
    if(t->source>=0x400000u || t->offset>65504u || (t->offset&31u)) return 0;
    uint32_t n=0;
    const uint8_t* p=CtAssetGet(a,CT_ASSET_LZ,t->source,&n);
    if(!p || n<12 || CtHdRead32(p)!=n-12 || t->offset>n-12 || n-12-t->offset<32) return 0;
    memcpy(out,p+12+t->offset,32);return 1;
  }
  if(t->kind!=CT_ORIGIN_BUS || t->source<0xc00000u ||
      t->source>0xffffe0u || (t->source&65535u)>65504u || t->offset) return 0;
  uint32_t off=t->source-0xc00000u;
  const uint8_t* found=NULL;
  for(uint32_t i=0;i<a->count;++i) {
    const uint8_t* e=a->data+12+(size_t)i*16;
    if(CtHdRead32(e)!=CT_ASSET_TABLE) continue;
    uint32_t begin=CtHdRead32(e+4),len=CtHdRead32(e+12);
    uint64_t end=(uint64_t)begin+len;
    if(!len || begin>=off+32u || end<=off) continue;
    if(found || begin>off || end<off+32u || end>0x400000u) return 0;
    found=a->data+CtHdRead32(e+8)+(off-begin);
  }
  if(!found) return 0;
  memcpy(out,found,32);return 1;
}
