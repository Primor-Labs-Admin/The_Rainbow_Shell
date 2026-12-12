#ifndef CT_TE_IDENTITY_H
#define CT_TE_IDENTITY_H
/* DEV05.12: canonical compatibility manifest for diagnostic snapshots.
 * No paths, file metadata, native structs, timestamps or display names are
 * hashed by this layer. Callers supply SHA-256 of the actual effective bytes.
 * A caller must explicitly attest coverage of EVERY category, including an
 * empty mod/external set; an incomplete manifest cannot produce an identity.
 * This is compatibility, not authenticity or permission to restore gameplay. */
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_ID_MAX_ITEMS 256u
#define CT_TE_ID_KEY_MAX 95u
#define CT_TE_ID_SCHEMA 1u
/* Changing interpretation requires a new schema. Mod keys MUST carry their
 * application order (e.g. 0001.translation.manifest, 0001.translation.data).
 * Effective configuration should be a canonical serialization, never a raw
 * CtSettings structure, with all live settings and relevant overrides. */
enum CtTeIdentityRole { CT_TE_ID_BUILD=1, CT_TE_ID_RUNTIME, CT_TE_ID_ASSETS,
  CT_TE_ID_CONFIG, CT_TE_ID_MODS, CT_TE_ID_EXTERNAL, CT_TE_ID_ROLE_COUNT=6 };
#define CT_TE_ID_ROLE_BIT(role) (1u<<((role)-1u))
#define CT_TE_ID_ALL ((1u<<CT_TE_ID_ROLE_COUNT)-1u)
typedef struct { unsigned role; const char* key; uint8_t digest[32]; } CtTeIdentityItem;
/* Logical ASCII keys are stable across installations. Do not use absolute or
 * relative file paths, filenames controlled by a manifest, or display names. */
static inline int CtTeIdentityKey(const char* key,size_t* n){
  if(!key||!n)return 0;
  size_t i=0;for(;i<=CT_TE_ID_KEY_MAX&&key[i];i++){
    unsigned char c=(unsigned char)key[i];
    if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return 0;
  }
  if(!i||i>CT_TE_ID_KEY_MAX||key[0]=='.'||key[i-1]=='.')return 0;*n=i;return 1;
}
static inline int CtTeIdentityCmp(const void* a,const void* b){
  const CtTeIdentityItem* x=*(const CtTeIdentityItem* const*)a;
  const CtTeIdentityItem* y=*(const CtTeIdentityItem* const*)b;
  return x->role==y->role?strcmp(x->key,y->key):(x->role<y->role?-1:1);
}
static inline int CtTeIdentityBuild(const CtTeIdentityItem* items,size_t count,unsigned covered,uint8_t out[32]){
  if(!out)return 0;
  memset(out,0,32);
  if(!items||!count||count>CT_TE_ID_MAX_ITEMS||covered!=CT_TE_ID_ALL)return 0;
  const CtTeIdentityItem* sorted[CT_TE_ID_MAX_ITEMS];
  unsigned seen=0;size_t total=20;
  for(size_t i=0;i<count;i++){
    const CtTeIdentityItem* x=&items[i];size_t k=0;unsigned nonzero=0;
    if(x->role<CT_TE_ID_BUILD||x->role>CT_TE_ID_EXTERNAL||!CtTeIdentityKey(x->key,&k))return 0;
    for(size_t j=0;j<32;j++)nonzero|=x->digest[j];
    if(!nonzero)return 0;
    seen|=CT_TE_ID_ROLE_BIT(x->role);sorted[i]=x;total+=8+k+32;
  }
  /* Build, runtime, assets and config can NEVER be empty. Explicit empty
   * mods/external categories are encoded in the coverage mask. */
  if((seen&15u)!=15u)return 0;
  qsort(sorted,count,sizeof sorted[0],CtTeIdentityCmp);
  for(size_t i=1;i<count;i++)if(!CtTeIdentityCmp(&sorted[i-1],&sorted[i]))return 0;
  uint8_t* b=malloc(total);if(!b)return 0;
  memcpy(b,"TRSCID01",8);CtTeStatePut32(b+8,CT_TE_ID_SCHEMA);CtTeStatePut32(b+12,covered);CtTeStatePut32(b+16,(uint32_t)count);
  size_t off=20;
  for(size_t i=0;i<count;i++){
    const CtTeIdentityItem* x=sorted[i];size_t k=strlen(x->key);
    CtTeStatePut32(b+off,x->role);CtTeStatePut32(b+off+4,(uint32_t)k);off+=8;
    memcpy(b+off,x->key,k);off+=k;memcpy(b+off,x->digest,32);off+=32;
  }
  CtTeSha256(b,total,out);free(b);return 1;
}
#endif
#endif
