/* Native Windows synthetic audit. Only a newly created private test directory. */
#include <windows.h>
#include <process.h>
#include <assert.h>
#include "ct_te_save_date.h"
static int child_lock(const char* path,int expected){
  int fd=CtSramLock(path);
  int ok=(fd>=0)==expected;
  if(fd>=0)close(fd);
  return ok?0:1;
}
static int valid(const uint8_t* b,size_t n){return n==8192&&b[0]!=0xff;}
int main(int argc,char** argv){
  if(argc==4&&!strcmp(argv[1],"child"))return child_lock(argv[2],atoi(argv[3]));
  assert(argc==3);
  char path[4096],bak[4096],autoPath[4096],autoBak[4096],meta[4096],out[17],dir[4096],linkPath[4096];
  assert(CT_PATH_IS_ABS(argv[1])&&CT_PATH_IS_ABS(argv[2]));
  assert(snprintf(dir,sizeof dir,"%s/test",argv[1])<(int)sizeof dir);
  assert(CreateDirectoryA(dir,NULL));
  snprintf(path,sizeof path,"%s/save.srm",dir);snprintf(bak,sizeof bak,"%s/save.srm.bak",dir);
  snprintf(autoPath,sizeof autoPath,"%s/save.srm.auto",dir);snprintf(autoBak,sizeof autoBak,"%s/save.srm.auto.bak",dir);
  snprintf(linkPath,sizeof linkPath,"%s",argv[2]);
  uint8_t a[8192]={0},b[8192]={0},got[8192];b[0]=7;
  assert(CtSramStore(path,a,sizeof a));assert(CtSramStore(path,b,sizeof b));
  int fd=CtSramLock(path);assert(fd>=0);
  assert(_spawnl(_P_WAIT,argv[0],argv[0],"child",path,"0",NULL)==0);close(fd);
  assert(_spawnl(_P_WAIT,argv[0],argv[0],"child",path,"1",NULL)==0);
  puts("WIN PASS process lock and release");
  HANDLE blocker=CreateFileA(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,NULL,OPEN_EXISTING,0,NULL);
  assert(blocker!=INVALID_HANDLE_VALUE);
  assert(!CtSramReplace(path,a,sizeof a));CloseHandle(blocker);
  assert(CtSramRead(path,got,sizeof got)==1&&!memcmp(got,b,sizeof b));
  assert(CtSramRead(bak,got,sizeof got)==1&&!memcmp(got,a,sizeof a));
  puts("WIN PASS actual sharing violation preserves active and backup");
  struct stat st;assert(!lstat(linkPath,&st)&&S_ISLNK(st.st_mode));
  assert(open(linkPath,O_RDONLY|O_NOFOLLOW|O_DIRECTORY)<0);
  assert(!CtSramReplace(linkPath,a,sizeof a));
  puts("WIN PASS reparse-point refusal (junction destination)");
  assert(CtSramCheckpointStoreChecked(path,".auto",a,sizeof a,valid));
  assert(CtSramCheckpointStoreChecked(path,".auto",b,sizeof b,valid));
  assert(CtSramRead(autoBak,got,sizeof got)==1&&!memcmp(got,a,sizeof a));
  assert(CtSramReplace(autoBak,(const uint8_t*)"bad",3));
  assert(!CtSramCheckpointStoreChecked(path,".auto",a,sizeof a,valid));
  assert(CtSramRead(autoPath,got,sizeof got)==1&&!memcmp(got,b,sizeof b));
  assert(CtSramRead(path,got,sizeof got)==1&&!memcmp(got,b,sizeof b));
  puts("WIN PASS independent recovery checkpoint and corrupt backup refusal");
  assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:35"));
  assert(CtTeSaveDateStoreAt(path,0,b,sizeof b,"15/12/2026 14:36"));
  assert(CtTeSaveDateRead(path,0,b,sizeof b,out)&&!strcmp(out,"15/12/2026 14:36"));
  assert(!CtTeSaveDateRead(path,0,a,sizeof a,out));
  assert(CtTeSaveDatePath(path,0,meta,sizeof meta));
  int dfd=open(dir,O_RDONLY|O_DIRECTORY|O_CLOEXEC);assert(dfd>=0);assert(fsync(dfd)==0);close(dfd);
  fd=open(path,O_RDWR|O_CLOEXEC);assert(fd>=0);assert(fsync(fd)==0);close(fd);
  puts("WIN PASS date binding and directory/file sync");
  WIN32_FIND_DATAA entry;char pattern[4096];snprintf(pattern,sizeof pattern,"%s/*",dir);
  HANDLE find=FindFirstFileA(pattern,&entry);assert(find!=INVALID_HANDLE_VALUE);
  do{assert(!strstr(entry.cFileName,".tmp."));}while(FindNextFileA(find,&entry));FindClose(find);
  puts("WIN PASS no leaked temporaries; synthetic audit completed");
  return 0;
}
