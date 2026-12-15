#include <assert.h>
#include "ct_te_boot_pick.h"
#include "ct_te_save_date.h"
int main(void){
 char dir[]="/tmp/trs-date-XXXXXX",path[4096],meta[4096],out[17];
 assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/ct_sram.srm",dir);
 uint8_t b[8192]={0};b[2560]=1;
 assert(CtTeBootPickParse("estado")==CT_TE_BOOT_ESTADO&&CtTeBootEstadoSlot("estado")==1);
 assert(CtTeBootPickParse("estado2")==CT_TE_BOOT_ESTADO&&CtTeBootEstadoSlot("estado2")==2);
 assert(CtTeBootPickParse("estado3")==CT_TE_BOOT_ESTADO&&CtTeBootEstadoSlot("estado3")==3);
 assert(CtTeBootPickParse("estado4")==-2&&CtTeBootPickParse("../estado")==-2);
 assert(!CtTeSaveDateRead(path,0,b,sizeof b,out));
 assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:35"));
 assert(CtTeSaveDateStoreAt(path,1,b,sizeof b,"16/12/2026 09:12"));
 assert(CtTeSaveDateRead(path,0,b,sizeof b,out)&&!strcmp(out,"15/12/2026 14:35"));
 assert(CtTeSaveDateRead(path,1,b,sizeof b,out)&&!strcmp(out,"16/12/2026 09:12"));
 assert(!CtTeSaveDateRead(path,2,b,sizeof b,out));
 assert(!CtTeSaveDateStoreAt(path,0,b,sizeof b,"31/02/2026 14:35"));
 b[0]=2;assert(!CtTeSaveDateRead(path,0,b,sizeof b,out));
 assert(CtTeSaveDateRead(path,1,b,sizeof b,out));
 for(int i=0;i<2;i++){assert(CtTeSaveDatePath(path,i,meta,sizeof meta));unlink(meta);}
 assert(!rmdir(dir));puts("save date and boot slot: 14 assertions passed");return 0;
}
