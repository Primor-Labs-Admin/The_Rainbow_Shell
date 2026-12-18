/* Synthetic integration: compile the actual production Stage2 copy in this TU.
 * Only the exercised functions are linked; no ROM or game assets. */
#include "../src/move.c"
#include <assert.h>
static uint8_t ram[0x20000], before[0x20000];

static void fixture(void) {
  memset(ram,0,sizeof ram);
  memset(&g_ctHdFrameAudit,0,sizeof g_ctHdFrameAudit);
  ram[0x0A00+2]=40; ram[0x0A80+2]=32;
  ram[0x0F01+2]=9; /* requested pose differs from shown pose */
  g_ctAnimShown[1]=7; g_ctAnimShownOk[1]=1;
  for(int p=0;p<4;p++) {
    int base=0x10000+0x4BC0+p*8;
    ram[base]=(uint8_t)(22+p*4); ram[base+1]=20;
    ram[base+6]=(uint8_t)p; ram[base+7]=0x20;
  }
  ram[0x10000+0x4F00+2]=0xaa;
}
int main(void) {
  fixture();
  ctOamStage2Copy(ram,2,0,1,0x0770,0x0907);
  memcpy(before,ram,sizeof ram);
  fixture();
  assert(CtHdFrameBegin(&g_ctHdFrameAudit,ram));
  ctOamStage2Copy(ram,2,0,1,0x0770,0x0907);
  assert(!memcmp(before,ram,sizeof ram)); /* complete WRAM byte identity */
  assert(CtHdFrameFinish(&g_ctHdFrameAudit,ram,ram+0x0700,0x220));
  for(int p=0;p<4;p++) {
    CtHdFramePiece *f=&g_ctHdFrameAudit.slot[28+p];
    assert(f->valid && f->obj==1 && f->frame==7 && f->piece==p);
    assert(f->anchor_x==40 && f->anchor_y==32 && f->hi==2);
  }
  fixture();g_ctAnimShownOk[1]=0;
  assert(CtHdFrameBegin(&g_ctHdFrameAudit,ram));
  ctOamStage2Copy(ram,2,0,1,0x0770,0x0907);
  assert(!CtHdFrameFinish(&g_ctHdFrameAudit,ram,ram+0x0700,0x220));
  fixture();
  assert(CtHdFrameBegin(&g_ctHdFrameAudit,ram));
  ctOamStage2Copy(ram,2,0,1,0x0770,0x0908); /* wrong high group */
  assert(!CtHdFrameFinish(&g_ctHdFrameAudit,ram,ram+0x0700,0x220));
  puts("HD frame emission: 3 scenarios OK; complete synthetic WRAM unchanged");
  return 0;
}
