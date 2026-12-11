#include <assert.h>
#include <stdio.h>
#include "ct_te_field_clock.h"
#include "romview.h"
static unsigned count;
#define CK(x) do{if(!(x)){fprintf(stderr,"DEV05.13 FAIL line %d\n",__LINE__);return 1;}count++;}while(0)
int main(void){
  CtTeFieldClock a={1234,0x7fff,0xfedcba98,1,0x21,1,256,0,1},b={0};
  uint8_t enc[CT_TE_FIELD_CLOCK_SIZE],copy[CT_TE_FIELD_CLOCK_SIZE];
  CK(CtTeFieldClockEncode(&a,enc));CK(CtTeFieldClockDecode(enc,sizeof enc,&b));CK(CtTeFieldClockEncode(&b,copy));CK(!memcmp(enc,copy,sizeof enc));
  for(size_t i=0;i<sizeof enc;i++){memcpy(copy,enc,sizeof enc);copy[i]^=1;CtTeFieldClock dest=a;CK(!CtTeFieldClockDecode(copy,sizeof copy,&dest));CK(!memcmp(&dest,&a,sizeof a));}
  for(size_t i=0;i<sizeof enc;i++)CK(!CtTeFieldClockDecode(enc,i,&b));
  a.blink=2;CK(!CtTeFieldClockEncode(&a,copy));a.blink=1;a.idle=0x8000;CK(!CtTeFieldClockEncode(&a,copy));
  memcpy(copy,enc,sizeof enc);CtTeStatePut32(copy+24,2);CtTeSha256(copy,48,copy+48);CK(!CtTeFieldClockDecode(copy,sizeof copy,&b));
  uint8_t data[48]={0},digest[32],next[32],back[32];memcpy(data,"CTAS",4);CtTeStatePut32(data+4,1);CtTeStatePut32(data+8,2);
  for(unsigned i=0;i<2;i++){uint8_t* e=data+12+i*16;CtTeStatePut32(e,CT_ASSET_TABLE);CtTeStatePut32(e+4,0x100+i*4);CtTeStatePut32(e+8,44+i*2);CtTeStatePut32(e+12,2);}
  data[44]=17;data[45]=32;data[46]=3;data[47]=55;
  CtAssets as={data,sizeof data,1,2};CtRomViewUse(NULL);CK(!CtRomViewEffectiveDigest(digest));CtRomViewUse(&as);
  CK(CtRomViewEffectiveDigest(digest));CK(CtRomViewEffectiveDigest(next));CK(!memcmp(digest,next,32));
  long n=0;uint8_t* writable=CtRomViewWritable(&n);CK(writable&&n>=0x106);CK(writable[0x100]==17);
  writable[0x100]^=1;CK(CtRomViewEffectiveDigest(next));CK(memcmp(digest,next,32)!=0);CK(CtRomByte(NULL,0,0x100)==16);
  writable[0x100]^=1;CK(CtRomViewEffectiveDigest(back));CK(!memcmp(digest,back,32));
  printf("DEV05.13 clocks/effective tables: %u checks passed\n",count);return 0;
}
