#include "ct_te_identity.h"
#include <stdio.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);return 1;} }while(0)
static void item(CtTeIdentityItem* x,unsigned role,const char* key,const char* value){
  x->role=role;x->key=key;CtTeSha256((const uint8_t*)value,strlen(value),x->digest);
}
static int zero(const uint8_t* h){for(int i=0;i<32;i++)if(h[i])return 0;return 1;}
int main(void){
  CtTeIdentityItem a[8],b[8];uint8_t ref[32],got[32],other[32];
  item(a,1,"motor","binary");item(a+1,2,"sdl","runtime");item(a+2,3,"effective","assets");item(a+3,4,"effective","settings");
  item(a+4,5,"0001.a","mod-a");item(a+5,5,"0002.b","mod-b");item(a+6,6,"voices","voice-data");item(a+7,6,"music","music-data");
  CHECK(CtTeIdentityBuild(a,8,CT_TE_ID_ALL,ref)&&!zero(ref));
  /* independent golden vector (Python hashlib over the documented wire form) */
  const uint8_t expected[32]={0x8a,0x69,0x3a,0x97,0x84,0x21,0x76,0x30,0xf5,0xe0,0x7a,0xe0,0x1e,0x06,0x19,0x39,0x71,0xcb,0x5c,0xe2,0x38,0x24,0xb4,0x8a,0x8f,0x0f,0xee,0xa0,0x93,0x10,0xbf,0x2e};CHECK(!memcmp(ref,expected,32));
  for(size_t shift=0;shift<8;shift++){
    for(size_t i=0;i<8;i++)b[i]=a[(i+shift)%8];
    CHECK(CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&!memcmp(ref,got,32));
  }
  for(size_t i=0;i<8;i++)for(size_t j=0;j<32;j++){
    memcpy(b,a,sizeof a);b[i].digest[j]^=1;CHECK(CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&memcmp(ref,got,32));
  }
  for(unsigned mask=0;mask<CT_TE_ID_ALL;mask++){
    memset(got,1,32);CHECK(!CtTeIdentityBuild(a,8,mask,got)&&zero(got));
  }
  CHECK(!CtTeIdentityBuild(a,8,CT_TE_ID_ALL|64u,got)&&zero(got));
  CHECK(CtTeIdentityBuild(a,4,CT_TE_ID_ALL,got)&&memcmp(ref,got,32));
  CHECK(CtTeIdentityBuild(a,6,CT_TE_ID_ALL,other)&&memcmp(got,other,32));
  for(size_t i=0;i<4;i++){
    for(size_t j=0,k=0;j<8;j++)if(j!=i)b[k++]=a[j];
    CHECK(!CtTeIdentityBuild(b,7,CT_TE_ID_ALL,got)&&zero(got));
  }
  memcpy(b,a,sizeof a);b[5]=b[4];CHECK(!CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&zero(got));
  memcpy(b,a,sizeof a);b[4].key="0002.a";b[5].key="0001.b";CHECK(CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&memcmp(ref,got,32));
  const char* bad[]={NULL,"","../x","/foo","C:foo","foo/bar","a b","A","é",".foo","foo.","a\n","aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"};
  for(size_t i=0;i<sizeof bad/sizeof bad[0];i++){
    memcpy(b,a,sizeof a);b[4].key=bad[i];CHECK(!CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&zero(got));
  }
  memcpy(b,a,sizeof a);b[0].role=0;CHECK(!CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&zero(got));
  memcpy(b,a,sizeof a);b[0].role=7;CHECK(!CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&zero(got));
  memcpy(b,a,sizeof a);memset(b[0].digest,0,32);CHECK(!CtTeIdentityBuild(b,8,CT_TE_ID_ALL,got)&&zero(got));
  CHECK(!CtTeIdentityBuild(NULL,8,CT_TE_ID_ALL,got)&&zero(got));
  CHECK(!CtTeIdentityBuild(a,0,CT_TE_ID_ALL,got)&&zero(got));
  CHECK(!CtTeIdentityBuild(a,CT_TE_ID_MAX_ITEMS+1,CT_TE_ID_ALL,got)&&zero(got));
  CHECK(!CtTeIdentityBuild(a,8,CT_TE_ID_ALL,NULL));
  printf("DEV05.12 identity: %u checks passed\n",checks);return 0;
}
