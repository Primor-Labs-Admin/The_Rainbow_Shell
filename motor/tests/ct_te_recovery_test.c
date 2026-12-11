#include "ct_te_minimap.h"
#include "ct_sram_io.h"
#include "ct_te_r14.h"
#include <assert.h>
#include <sys/wait.h>
int main(void){
 uint8_t src[256*224*3], dst[sizeof src], mask[4096]={0};memset(src,0x77,sizeof src);memset(dst,0x33,sizeof dst);
 mask[3*64+4]=1;
 assert(!CtTeMinimapDraw(src,dst,sizeof dst-1,256,224,mask,128,96,1));assert(dst[0]==0x33);
 assert(!CtTeMinimapDraw(src,dst,sizeof dst,256,224,mask,2048,96,1));
 assert(!CtTeMinimapDraw(src,src,sizeof src,256,224,mask,128,96,1));
 assert(CtTeMinimapDraw(src,dst,sizeof dst,256,224,mask,128,96,1));assert(dst[0]==0x77&&src[sizeof src-1]==0x77);
 unsigned gold=0,green=0,unknown=0;for(size_t i=0;i<sizeof dst;i+=3){if(dst[i]==255&&dst[i+1]==224)gold++;if(dst[i]==73&&dst[i+1]==156)green++;if(dst[i]==32&&dst[i+1]==41)unknown++;}
 assert(gold&&unknown&&green==0);mask[45*64+20]=1;
 assert(CtTeMinimapDraw(src,dst,sizeof dst,256,224,mask,128,96,2));green=0;for(size_t i=0;i<sizeof dst;i+=3)if(dst[i]==73&&dst[i+1]==156)green++;assert(green);
 char dir[]="/tmp/te-lock-XXXXXX",path[4096],lock[4096];assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/battery.srm",dir);snprintf(lock,sizeof lock,"%s.lock",path);
 uint8_t data[8192]={0},readback[8192];assert(CtSramStore(path,data,sizeof data));int fd=CtSramLock(path);assert(fd>=0);pid_t p=fork();assert(p>=0);if(!p){close(fd);_exit(CtSramLock(path)<0?0:1);}int status;assert(waitpid(p,&status,0)==p&&WIFEXITED(status)&&WEXITSTATUS(status)==0);close(fd);fd=CtSramLock(path);assert(fd>=0);close(fd);assert(CtSramRead(path,readback,sizeof readback)==1&&!memcmp(data,readback,sizeof data));unlink(lock);unlink(path);assert(symlink("/dev/null",lock)==0);assert(CtSramLock(path)<0);unlink(lock);rmdir(dir);
 puts("PASS: minimap bounds, discovery colors, unchanged framebuffer, save mutual exclusion, symlink refusal, byte-preserved save");return 0;
}
