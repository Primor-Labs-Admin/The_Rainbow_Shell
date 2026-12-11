#include <stdio.h>
#include "ct_te_field_video.h"
static unsigned count;
#define CK(x) do{if(!(x)){fprintf(stderr,"FAIL video %d\n",__LINE__);return 1;}count++;}while(0)
int main(void){
  static CtTeFieldVideo a,b,sentinel;uint8_t id[32]={1},wrong[32]={2},*p=NULL,*q=NULL;size_t n=0,m=0;
  for(unsigned i=0;i<CT_TE_VIDEO_WORDS;i++)a.vram[i]=(uint16_t)(i*19u+0x1234);
  for(unsigned i=0;i<CT_TE_VIDEO_CGRAM;i++)a.cgram[i]=(uint8_t)(i*7u);
  for(unsigned i=0;i<CT_TE_VIDEO_OAM;i++)a.oam[i]=(uint8_t)(i*13u);
  CK(CtTeVideoEncode(a.vram,a.cgram,a.oam,511,123,id,&p,&n));CK(n==CT_TE_VIDEO_SIZE);CK(p[88]==0x34&&p[89]==0x12);
  CK(CtTeVideoDecode(p,n,511,123,id,a.oam,&b));CK(!memcmp(&a,&b,sizeof a));CK(CtTeVideoEncode(b.vram,b.cgram,b.oam,511,123,id,&q,&m));CK(n==m&&!memcmp(p,q,n));CK(CtTeVideoProbe(a.vram,a.cgram,a.oam,511,123,id));
  memset(&sentinel,0xa5,sizeof sentinel);b=sentinel;
  CK(!CtTeVideoDecode(p,n,510,123,id,a.oam,&b));CK(!CtTeVideoDecode(p,n,511,124,id,a.oam,&b));CK(!CtTeVideoDecode(p,n,511,123,wrong,a.oam,&b));CK(!memcmp(&b,&sentinel,sizeof b));
  for(size_t i=0;i<88;i++){p[i]^=1;CK(!CtTeVideoDecode(p,n,511,123,id,a.oam,&b));p[i]^=1;CK(!memcmp(&b,&sentinel,sizeof b));}
  for(size_t i=88;i<n;i+=521){p[i]^=1;CK(!CtTeVideoDecode(p,n,511,123,id,a.oam,&b));p[i]^=1;CK(!memcmp(&b,&sentinel,sizeof b));}
  for(size_t i=0;i<n;i+=997)CK(!CtTeVideoDecode(p,i,511,123,id,a.oam,&b));
  CK(!CtTeVideoDecode(p,n-1,511,123,id,a.oam,&b));CK(!CtTeVideoDecode(p,n+1,511,123,id,a.oam,&b));
  p[n-1]^=1;memset(p+56,0,32);uint8_t h[32];CtTeSha256(p,n,h);memcpy(p+56,h,32);CK(!CtTeVideoDecode(p,n,511,123,id,a.oam,&b));CK(!memcmp(&b,&sentinel,sizeof b));
  free(p);free(q);p=NULL;q=NULL;CK(!CtTeVideoEncode(a.vram,a.cgram,a.oam,512,123,id,&p,&n));CK(!p&&!n);CK(!CtTeVideoEncode(a.vram,a.cgram,a.oam,511,0x80000000u,id,&p,&n));
  printf("DEV05.15 field video: %u checks passed\n",count);return 0;
}
