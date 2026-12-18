#include "../src/ct_hd_frame_audit.h"
#include <assert.h>
#include <stdlib.h>

static uint8_t context[1], other[1], oam[CT_FRAME_OAM_BYTES];
static CtHdFrameAudit a;
static void begin(void) {
  memset(oam,0,sizeof oam);
  assert(CtHdFrameBegin(&a,context));
}
static int add(int slot,int obj,int frame,int piece,int count) {
  oam[slot*4]=(uint8_t)(slot*3);
  oam[slot*4+1]=31;
  oam[slot*4+3]=0x20;
  oam[0x200+slot/4]|=(uint8_t)(3<<((slot&3)*2));
  return CtHdFrameRecord(&a,context,oam,sizeof oam,slot,obj,frame,piece,count,40,32);
}
static int finish(void) { return CtHdFrameFinish(&a,context,oam,sizeof oam); }
static void group(int first,int obj,int frame,int n) {
  for(int i=0;i<n;++i) assert(add(first+i,obj,frame,i,n));
}
int main(void) {
  /* Two instances of one pose must not collapse into one. */
  begin();group(4,1,17,4);group(12,2,17,4);assert(finish());
  assert(a.slot[4].obj!=a.slot[12].obj && a.slot[4].frame==a.slot[12].frame);
  assert(a.slot[4].hi==3); assert(a.slot[4].main[0]==12);
  uint64_t pass=a.pass;
  /* New pass clears old records and preserves monotonic observation ID. */
  begin();group(20,1,18,8);assert(finish());
  assert(a.pass==pass+1 && !a.slot[4].valid && a.slot[20].frame==18);
  /* Incomplete group, duplicates and mixed frame rejected. */
  begin();assert(add(4,1,17,0,4));assert(!finish());
  begin();assert(add(4,1,17,0,4));assert(!add(4,1,17,1,4));assert(!finish());
  begin();assert(add(4,1,17,0,4));assert(add(5,1,18,1,4));
  assert(add(6,1,17,2,4));assert(add(7,1,17,3,4));assert(!finish());
  begin();assert(!add(4,1,255,0,4));assert(!finish());
  begin();group(4,1,17,4);oam[4*4]^=1;assert(!finish());
  begin();group(4,1,17,4);oam[0x201]^=1;assert(!finish());
  begin();group(4,1,17,4);assert(!CtHdFrameFinish(&a,other,oam,sizeof oam));
  begin();group(4,1,17,4);CtHdFrameAbort(&a);assert(!finish());
  /* Same logical piece in different slots is not a complete group. */
  begin();assert(add(4,1,17,0,4));assert(add(5,1,17,0,4));assert(!finish());
  /* Wide sprite class, 24 pieces. */
  begin();group(4,1,7,24);assert(finish());
  FILE *out=tmpfile();assert(out);CtHdFrameTrace(&a,out);
  rewind(out);char line[512];unsigned lines=0;
  while(fgets(line,sizeof line,out)) ++lines;
  fclose(out);assert(lines==25);
  a.pass=UINT64_MAX;assert(!CtHdFrameBegin(&a,context));
  puts("HD frame audit: 13 scenarios OK (synthetic OAM)");
  return 0;
}
