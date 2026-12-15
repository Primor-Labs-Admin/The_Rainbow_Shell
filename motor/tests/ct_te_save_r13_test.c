/* R13 fault and concurrency regression, isolated synthetic directory. */
#include "ct_te_save_date.h"
#include <assert.h>
#include <sys/wait.h>
#include <sys/resource.h>
#include <signal.h>
int main(void){
  char dir[]="/tmp/trs-r13-save-XXXXXX",path[256],bak[256],lock[256],blocked[256],alias[256],meta[256],out[17];
  assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/save.srm",dir);
  snprintf(bak,sizeof bak,"%s/save.srm.bak",dir);snprintf(lock,sizeof lock,"%s/save.srm.lock",dir);
  snprintf(blocked,sizeof blocked,"%s/blocked",dir);snprintf(alias,sizeof alias,"%s/alias",dir);
  uint8_t a[8192]={0},b[8192]={0},got[8192];b[0]=7;
  assert(CtSramStore(path,a,sizeof a));assert(CtSramStore(path,b,sizeof b));
  int fd=CtSramLock(path);assert(fd>=0);
  pid_t pid=fork();assert(pid>=0);
  if(pid==0){close(fd);int other=CtSramLock(path);if(other>=0){close(other);_exit(1);}_exit(0);}
  int status;assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
  close(fd);fd=CtSramLock(path);assert(fd>=0);close(fd);
  /* A real short write in a child: no disk exhaustion or real profile needed. */
  pid=fork();assert(pid>=0);
  if(pid==0){
    struct rlimit cap={1024,1024};
    if(signal(SIGXFSZ,SIG_IGN)==SIG_ERR||setrlimit(RLIMIT_FSIZE,&cap)!=0)_exit(2);
    _exit(CtSramReplace(path,a,sizeof a)?1:0);
  }
  assert(waitpid(pid,&status,0)==pid&&WIFEXITED(status)&&WEXITSTATUS(status)==0);
  assert(CtSramRead(path,got,sizeof got)==1&&!memcmp(got,b,sizeof b));
  assert(CtSramRead(bak,got,sizeof got)==1&&!memcmp(got,a,sizeof a));
  assert(mkdir(blocked,0700)==0);assert(!CtSramReplace(blocked,a,sizeof a));
  assert(symlink(path,alias)==0);assert(!CtSramReplace(alias,a,sizeof a));
  assert(CtSramRead(path,got,sizeof got)==1&&!memcmp(got,b,sizeof b));
  assert(CtSramRead(bak,got,sizeof got)==1&&!memcmp(got,a,sizeof a));
  assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:35"));
  assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:36"));
  assert(CtTeSaveDateRead(path,0,b,sizeof b,out)&&!strcmp(out,"15/12/2026 14:36"));
  assert(!CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 24:00"));
  assert(CtTeSaveDateRead(path,0,b,sizeof b,out)&&!strcmp(out,"15/12/2026 14:36"));
  assert(CtTeSaveDatePath(path,0,meta,sizeof meta));
  assert(!unlink(meta));assert(!unlink(alias));assert(!rmdir(blocked));assert(!unlink(lock));assert(!unlink(bak));assert(!unlink(path));assert(!rmdir(dir));
  puts("PASS R13: process lock, short write, blocked publication, symlink refusal, intact backup and SRAM, identical-byte date refresh, invalid date retained, no leaked temporaries");return 0;
}
