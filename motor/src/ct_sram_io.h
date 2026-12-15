#ifndef CT_SRAM_IO_H
#define CT_SRAM_IO_H
#include "ct_path_abs.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include <unistd.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/file.h>
/* Session lock: never unlink lock inode; releasing process closes it automatically. */
static inline int CtSramLock(const char* path){
  char p[4096];if(!path||!CT_PATH_IS_ABS(path))return -1;
  int n=snprintf(p,sizeof p,"%s.lock",path);if(n<0||n>=(int)sizeof p)return -1;
  int fd=open(p,O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);if(fd<0)return -1;
  struct stat st;if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_uid!=geteuid()||flock(fd,LOCK_EX|LOCK_NB)){close(fd);return -1;}
  return fd;
}
/* Linux/POSIX: distinguish absent, valid length, and damaged/unreadable. */
static inline int CtSramRead(const char* path,uint8_t* out,size_t n) {
  int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0) return errno==ENOENT?0:-1;
  struct stat st;
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=(off_t)n){close(fd);return -1;}
  FILE* f=fdopen(fd,"rb");
  if(!f){close(fd);return -1;}
  int ok=fread(out,1,n,f)==n && fgetc(f)==EOF && !ferror(f);
  if(fclose(f))ok=0;
  return ok?1:-1;
}
/* On POSIX, hold the immediate parent through publication and sync the rename.
 * Never report a committed rename as a failed write (callers would roll back WRAM).
 * A failed post-rename sync is explicitly logged as uncertain durability. */
static inline int CtSramReplace(const char* path,const uint8_t* bytes,size_t n) {
  if(!path||!bytes||!n)return 0;
  char tmp[4096];
  int k=snprintf(tmp,sizeof tmp,"%s.tmp.XXXXXX",path);
  if(k<0||k>=(int)sizeof tmp)return 0;
#ifndef CT_WIN_POSIX
  char parent[4096];
  const char* slash=strrchr(path,'/');
  size_t len=slash?(size_t)(slash-path):0;
  if(len>=sizeof parent)return 0;
  if(!slash)strcpy(parent,".");
  else if(!len)strcpy(parent,"/");
  else {memcpy(parent,path,len);parent[len]=0;}
  int dirfd=open(parent,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
  if(dirfd<0)return 0;
#endif
#ifndef CT_WIN_POSIX
  const char* name=slash?slash+1:path;
  if(!*name||!strcmp(name,".")||!strcmp(name,"..")){close(dirfd);return 0;}
  char tempname[4096];
  int fd=-1;
  /* O_EXCL prevents clobbering any pre-existing file, even with concurrent calls. */
  for(unsigned attempt=0;attempt<128;attempt++){
    int m=snprintf(tempname,sizeof tempname,"%s.tmp.%ld.%u",name,(long)getpid(),attempt);
    if(m<0||(size_t)m>=sizeof tempname)break;
    fd=openat(dirfd,tempname,O_WRONLY|O_CREAT|O_EXCL|O_NOFOLLOW|O_CLOEXEC,0600);
    if(fd>=0||errno!=EEXIST)break;
  }
#else
  int fd=mkstemp(tmp);
#endif
  if(fd<0){
#ifndef CT_WIN_POSIX
    close(dirfd);
#endif
    return 0;
  }
  FILE* f=fdopen(fd,"wb");
  if(!f){close(fd);
#ifndef CT_WIN_POSIX
    unlinkat(dirfd,tempname,0);close(dirfd);
#else
    unlink(tmp);
#endif
    return 0;}
  int ok=fwrite(bytes,1,n,f)==n && fflush(f)==0 && fsync(fd)==0;
  if(fclose(f))ok=0;
#ifndef CT_WIN_POSIX
  /* Refuse a replaced parent observed before publication; rename relative to the
   * held directory, not a newly resolved path. Ancestor races are not eliminated. */
  struct stat held,now,target;
  int target_ok=fstatat(dirfd,name,&target,AT_SYMLINK_NOFOLLOW)==0 ? S_ISREG(target.st_mode) : errno==ENOENT;
  if(ok && target_ok && !fstat(dirfd,&held) && !lstat(parent,&now) &&
      held.st_dev==now.st_dev && held.st_ino==now.st_ino &&
      renameat(dirfd,tempname,dirfd,name)==0){
    if(fsync(dirfd)!=0)fprintf(stderr,"[save] directory sync failed after rename; durability uncertain\n");
    close(dirfd);return 1;
  }
  unlinkat(dirfd,tempname,0);close(dirfd);return 0;
#else
  struct stat target;
  int target_ok=lstat(path,&target)==0 ? S_ISREG(target.st_mode) : errno==ENOENT;
  if(ok && target_ok && rename(tmp,path)==0)return 1;
  unlink(tmp);return 0;
#endif
}
/* Preserve previous exact-size battery; refuse to overwrite a damaged file.
 * Caller decides whether to restore a backup, never silently here. */
static inline int CtSramStore(const char* path,const uint8_t* bytes,size_t n) {
  if(!path||!bytes||!n||n>8192)return 0;
  uint8_t prior[8192];
  int r=CtSramRead(path,prior,n);
  if(r<0)return 0;
  if(r==1){
    char backup[4096];
    int k=snprintf(backup,sizeof backup,"%s.bak",path);
    if(k<0||k>=(int)sizeof backup)return 0;
    uint8_t previousBackup[8192];
    if(CtSramRead(backup,previousBackup,n)<0)return 0;
    if(!CtSramReplace(backup,prior,n))return 0;
  }
  return CtSramReplace(path,bytes,n);
}
/* Caller owns active battery session lock; do not rotate corrupt copies. */
typedef int (*CtSramCheckpointValidator)(const uint8_t*,size_t);
static inline int CtSramCheckpointStoreChecked(const char* active,const char* suffix,const uint8_t* bytes,size_t n,CtSramCheckpointValidator valid) {
  if(!active||!CT_PATH_IS_ABS(active)||!suffix||!bytes||n!=8192||!valid||!valid(bytes,n)||
     (strcmp(suffix,".auto")&&strcmp(suffix,".quick")))return 0;
  char path[4096],backup[4096];
  int k=snprintf(path,sizeof path,"%s%s",active,suffix);
  if(k<0||k>=(int)sizeof path)return 0;
  k=snprintf(backup,sizeof backup,"%s.bak",path);
  if(k<0||k>=(int)sizeof backup)return 0;
  uint8_t probe[8192];
  if(CtSramRead(active,probe,n)<0)return 0;
  int r=CtSramRead(path,probe,n);if(r<0||(r==1&&!valid(probe,n)))return 0;
  r=CtSramRead(backup,probe,n);if(r<0||(r==1&&!valid(probe,n)))return 0;
  return CtSramStore(path,bytes,n);
}
/* Independent recovery checkpoints: never write the active SRAM path. */
static inline int CtSramCheckpointStore(const char* active,const char* suffix,const uint8_t* bytes,size_t n) {
  if(!active||!CT_PATH_IS_ABS(active)||!suffix||!bytes||n!=8192||
     (strcmp(suffix,".auto")&&strcmp(suffix,".quick")))return 0;
  char path[4096],backup[4096];
  int k=snprintf(path,sizeof path,"%s%s",active,suffix);
  if(k<0||k>=(int)sizeof path)return 0;
  k=snprintf(backup,sizeof backup,"%s.bak",path);
  if(k<0||k>=(int)sizeof backup)return 0;
  uint8_t probe[8192];
  if(CtSramRead(active,probe,n)<0||CtSramRead(path,probe,n)<0||CtSramRead(backup,probe,n)<0)return 0;
  return CtSramStore(path,bytes,n);
}
#endif
#endif
