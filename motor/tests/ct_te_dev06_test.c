#include "ct_sram_io.h"
#include "ct_te_fast_forward.h"
#include "menu.h"
#include <assert.h>
static unsigned checks;
#define CK(x) do{++checks;if(!(x)){fprintf(stderr,"DEV06 line %d: %s\n",__LINE__,#x);exit(1);}}while(0)
static int valid(const uint8_t* b,size_t n){return CtMenuSaveSlotValid(b,(long)n,0);}
int main(void){
 CtTeFastForward f={0}; CK(CtTeFastFrameMs(&f)>16&&CtTeFastFrameMs(&f)<17);
 CK(!CtTeFastUpdate(&f,1,0)); CK(!CtTeFastUpdate(&f,0,1)); CK(CtTeFastUpdate(&f,1,1));
 CK(CtTeFastFrameMs(&f)>8&&CtTeFastFrameMs(&f)<9); CK(CtTeFastUpdate(&f,0,1)); CK(!CtTeFastUpdate(&f,1,1));
 CK(CtTeFastUpdate(&f,1,1)); CK(!CtTeFastUpdate(&f,0,0)); CK(!CtTeFastUpdate(&f,0,1));
 for(unsigned i=0;i<16;i++){CK(CtTeFastUpdate(&f,1,1));CK(!CtTeFastUpdate(&f,1,0));}
 char dir[]="/tmp/trs06-checkpoint-XXXXXX",base[4096],p[4096],b[4096],q[4096],l[4096]; CK(mkdtemp(dir));
 snprintf(base,sizeof base,"%s/sram",dir);snprintf(p,sizeof p,"%s/sram.auto",dir);snprintf(b,sizeof b,"%s/sram.auto.bak",dir);snprintf(q,sizeof q,"%s/sram.quick",dir);snprintf(l,sizeof l,"%s/sram.lock",dir);
 static uint8_t ram[0x20000],a[8192],z[8192],out[8192],bad[8192];
 CK(CtMenuSaveWrite(a,sizeof a,0,ram)>0); CK(valid(a,sizeof a)); ram[0x100]=42; CK(CtMenuSaveWrite(z,sizeof z,0,ram)>0);CK(valid(z,sizeof z));CK(memcmp(a,z,sizeof a));
 CK(CtSramReplace(base,a,sizeof a)); int lock=CtSramLock(base);CK(lock>=0);
 CK(CtSramCheckpointStoreChecked(base,".auto",a,sizeof a,valid)); CK(CtSramCheckpointStoreChecked(base,".auto",z,sizeof z,valid));
 CK(CtSramRead(b,out,sizeof out)==1&&!memcmp(out,a,sizeof a)); CK(CtSramRead(p,out,sizeof out)==1&&!memcmp(out,z,sizeof z));
 CK(CtSramCheckpointStoreChecked(base,".quick",a,sizeof a,valid)); CK(CtSramRead(q,out,sizeof out)==1&&!memcmp(out,a,sizeof a));
 memcpy(bad,z,sizeof z);bad[0]^=1;CK(!valid(bad,sizeof bad));CK(!CtSramCheckpointStoreChecked(base,".auto",bad,sizeof bad,valid));
 CK(CtSramReplace(p,bad,sizeof bad));CK(!CtSramCheckpointStoreChecked(base,".auto",a,sizeof a,valid));CK(CtSramRead(b,out,sizeof out)==1&&!memcmp(out,a,sizeof a));CK(CtSramRead(p,out,sizeof out)==1&&!memcmp(out,bad,sizeof bad));
 CK(CtSramReplace(p,z,sizeof z));CK(CtSramReplace(b,bad,sizeof bad));CK(!CtSramCheckpointStoreChecked(base,".auto",a,sizeof a,valid));CK(CtSramRead(p,out,sizeof out)==1&&!memcmp(out,z,sizeof z));
 CK(!CtSramCheckpointStoreChecked(base,".bak",a,sizeof a,valid));CK(!CtSramCheckpointStoreChecked(base,".auto",a,sizeof a-1,valid));CK(CtSramRead(base,out,sizeof out)==1&&!memcmp(out,a,sizeof a));
 close(lock);unlink(l);unlink(base);unlink(p);unlink(b);unlink(q);rmdir(dir);
 printf("DEV06 checkpoint checksum and pacing policy: %u checks passed\n",checks);return 0;
}
