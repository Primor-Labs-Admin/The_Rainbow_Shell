/* R13: controlled process exits around publication, never an actual power cut. */
#include <assert.h>
#include <dirent.h>
#include <sys/wait.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
static int crash_at, syncs;
static int crash_sync(int fd){
  int rc=fsync(fd);
  if(rc!=0)return rc;
  ++syncs;
  if((crash_at==1&&syncs==1)||(crash_at==3&&syncs==2))_exit(70+crash_at);
  return rc;
}
static int crash_rename(int fromfd,const char* from,int tofd,const char* to);
#define fsync crash_sync
#define renameat crash_rename
#include "ct_sram_io.h"
#undef fsync
#undef renameat
static int crash_rename(int fromfd,const char* from,int tofd,const char* to){
  int rc=renameat(fromfd,from,tofd,to);
  if(rc==0&&crash_at==2)_exit(72);
  return rc;
}
int main(void){
  char dir[]="/tmp/trs-r13-crash-XXXXXX",path[256],bak[256],tmp[512];
  assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/save.srm",dir);snprintf(bak,sizeof bak,"%s/save.srm.bak",dir);
  uint8_t old[8192]={0},next[8192]={0},got[8192];next[0]=5;
  assert(CtSramReplace(bak,old,sizeof old));
  for(int phase=1;phase<=3;phase++){
    assert(CtSramReplace(path,old,sizeof old));
    pid_t child=fork();assert(child>=0);
    if(child==0){crash_at=phase;syncs=0;(void)CtSramReplace(path,next,sizeof next);_exit(99);}
    int st;assert(waitpid(child,&st,0)==child&&WIFEXITED(st)&&WEXITSTATUS(st)==70+phase);
    assert(CtSramRead(path,got,sizeof got)==1&&!memcmp(got,phase==1?old:next,sizeof got));
    assert(CtSramRead(bak,got,sizeof got)==1&&!memcmp(got,old,sizeof got));
    DIR* d=opendir(dir);assert(d);struct dirent* ent;unsigned orphan=0;
    while((ent=readdir(d))){if(!strncmp(ent->d_name,"save.srm.tmp.",13)){orphan++;snprintf(tmp,sizeof tmp,"%s/%s",dir,ent->d_name);assert(!unlink(tmp));}}
    closedir(d);assert(orphan==(phase==1?1u:0u));
    printf("PASS crash phase %d: exact active/backup; orphan=%u\n",phase,orphan);
  }
  assert(!unlink(path)&&!unlink(bak)&&!rmdir(dir));puts("PASS controlled process interruption; not a power-cut test");return 0;
}
