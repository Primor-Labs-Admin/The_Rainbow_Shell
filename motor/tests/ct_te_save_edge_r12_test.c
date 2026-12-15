/* R12: synthetic edge cases only. No player profile or ROM. */
#include "ct_te_save_date.h"
#include <assert.h>
int main(void){
 char dir[]="/tmp/trs-edge-XXXXXX",path[4096],bak[4096],date[4096],sentinel[4096],out[17];
 assert(mkdtemp(dir)); snprintf(path,sizeof path,"%s/battery.srm",dir); snprintf(bak,sizeof bak,"%s/battery.srm.bak",dir); snprintf(sentinel,sizeof sentinel,"%s/sentinel",dir);
 uint8_t a[8192]={0},b[8192]={0},c[8192]={0},readback[8192]; b[0]=1;c[0]=2;
 assert(CtSramStore(path,a,sizeof a)); assert(CtSramStore(path,b,sizeof b));
 assert(CtSramRead(path,readback,sizeof readback)==1&&!memcmp(b,readback,sizeof b)); assert(CtSramRead(bak,readback,sizeof readback)==1&&!memcmp(a,readback,sizeof a));
 assert(CtSramReplace(bak,(const uint8_t*)"bad",3)); assert(!CtSramStore(path,c,sizeof c)); assert(CtSramRead(path,readback,sizeof readback)==1&&!memcmp(b,readback,sizeof b));
 assert(CtSramRead(bak,readback,3)==1&&!memcmp(readback,"bad",3));
 assert(CtTeSaveDatePath(path,0,date,sizeof date)); assert(CtSramReplace(sentinel,(const uint8_t*)"keep",4)); assert(symlink(sentinel,date)==0);
 assert(!CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:35")); assert(!CtTeSaveDateRead(path,0,b,sizeof b,out)); assert(CtSramRead(sentinel,readback,4)==1&&!memcmp(readback,"keep",4));
 assert(!unlink(date)); assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"29/02/2028 23:59")); assert(!CtTeSaveDateStoreAt(path,0,b,sizeof b,"29/02/2027 23:59")); assert(CtTeSaveDateRead(path,0,b,sizeof b,out)&&!strcmp(out,"29/02/2028 23:59"));
 assert(!CtTeSaveDateRead(path,0,c,sizeof c,out)); assert(CtSramRead(path,readback,sizeof readback)==1&&!memcmp(b,readback,sizeof b));
 unlink(date);unlink(sentinel);unlink(bak);unlink(path);assert(!rmdir(dir));puts("PASS: backup rotation; corrupt backup refusal; original bytes; symlink/date refusal; leap day; stale hash; SRAM unchanged");return 0;
}
