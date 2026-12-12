#ifndef CT_TE_R14_H
#define CT_TE_R14_H
/* R14 (frente B): per-save persistence of the TE-21 discovery history.
 *
 * File: "<battery>.map.slotN" (N = 0..2), sibling of the CT_SRAM battery.
 * Content: the R13 TRM1 snapshot, exactly CT_TE_HISTORY_BYTES (8232) bytes:
 * "TRM1" + 32-byte identity + 16 packed 64x64 masks + CRC32 (little endian).
 *
 * Identity: SHA-256 of the save slot's whole checksummed span in the 8 KB
 * battery image, bytes [base, base+0x0A00) with base = 0x0000/0x0A00/0x1400
 * (ROM table FF/FBE1, span FF/FBE7; see menu.c CT_SAVE_SLOT_BASE). No meaning
 * is assigned to any individual field: the hash only binds the map to that
 * exact slot content. The span includes the "Save #" word at +0x059C, which
 * FF/FA05 increments on every save (menu.c), so each save produces a new
 * identity and a map written for an older save of the same slot is refused.
 * The caller must check CtMenuSaveSlotValid before deriving an identity.
 *
 * Safety: refuse symlinks, directories, non-regular files and wrong sizes;
 * write to an exclusive temporary (mkstemp), fsync, rename, fsync directory;
 * keep the previous map as ".bak" (never restored automatically).
 * CRC32 detects accidental damage only, not forgery.
 * Not here: graphical minimap, terrain, era names, auto-restore of .bak. */
#include "ct_te_r11.h"
#include "ct_sram_io.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <libgen.h>

#ifndef CT_TE_R14_WRITE                 /* tests may inject a failing write */
#define CT_TE_R14_WRITE(fd,p,n) write((fd),(p),(n))
#endif

#define CT_TE_MAP_SLOTS 3
#define CT_TE_MAP_SLOT_SPAN 0x0A00u
#define CT_TE_MAP_SRAM_BYTES 0x2000u

#include "ct_te_sha256.h"

/* Identity of one battery slot (see header comment). 1 = ok. */
static inline int CtTeMapSlotIdentity(const uint8_t* sram,size_t len,unsigned slot,uint8_t id[32]){
  if(!sram||!id||len!=CT_TE_MAP_SRAM_BYTES||slot>=CT_TE_MAP_SLOTS)return 0;
  CtTeSha256(sram+(size_t)slot*CT_TE_MAP_SLOT_SPAN,CT_TE_MAP_SLOT_SPAN,id);
  return CtTeHistoryIdentity(id);
}
static inline int CtTeMapPath(const char* battery,unsigned slot,char* out,size_t cap){
  if(!battery||!*battery||!out||slot>=CT_TE_MAP_SLOTS)return 0;
  int k=snprintf(out,cap,"%s.map.slot%u",battery,slot);
  return k>0&&(size_t)k<cap;
}
/* 1 = exact-size regular file read, 0 = absent, -1 = symlink/dir/size/IO. */
static inline int CtTeMapReadRaw(const char* path,uint8_t out[CT_TE_HISTORY_BYTES]){
  int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
  if(fd<0)return errno==ENOENT?0:-1;
  struct stat st;
  if(fstat(fd,&st)||!S_ISREG(st.st_mode)||st.st_size!=(off_t)CT_TE_HISTORY_BYTES){close(fd);return -1;}
  size_t got=0;
  while(got<CT_TE_HISTORY_BYTES){
    ssize_t k=read(fd,out+got,CT_TE_HISTORY_BYTES-got);
    if(k<=0){close(fd);return -1;}
    got+=(size_t)k;
  }
  uint8_t extra;ssize_t more=read(fd,&extra,1);
  if(close(fd)||more!=0)return -1;
  return 1;
}
/* Exclusive temp + fsync + rename + directory fsync. Old file intact on failure. */
static inline int CtTeMapReplace(const char* path,const uint8_t* bytes,size_t n){
  char tmp[4096],dir[4096];
  int k=snprintf(tmp,sizeof tmp,"%s.tmp.XXXXXX",path);
  if(k<0||k>=(int)sizeof tmp)return 0;
  k=snprintf(dir,sizeof dir,"%s",path);
  if(k<0||k>=(int)sizeof dir)return 0;
  int fd=mkstemp(tmp);
  if(fd<0)return 0;
  size_t put=0;int ok=1;
  while(ok&&put<n){
    ssize_t w=CT_TE_R14_WRITE(fd,bytes+put,n-put);
    if(w<=0)ok=0;else put+=(size_t)w;
  }
  if(ok&&fsync(fd))ok=0;
  if(close(fd))ok=0;
  if(!ok||rename(tmp,path)){unlink(tmp);return 0;}
  int dfd=open(dirname(dir),O_RDONLY|O_DIRECTORY);
  if(dfd>=0){(void)fsync(dfd);close(dfd);}
  return 1;
}
/* Store history for slot. Previous map (any identity) moves to ".bak".
 * Refuses when the map or its .bak is a symlink, directory or wrong size. */
static inline int CtTeMapStore(const char* battery,unsigned slot,const CtTeWorldHistory* h,const uint8_t id[32]){
  char path[4096],bak[4096];
  uint8_t enc[CT_TE_HISTORY_BYTES],prior[CT_TE_HISTORY_BYTES],probe[CT_TE_HISTORY_BYTES];
  if(!h||!CtTeMapPath(battery,slot,path,sizeof path))return 0;
  int k=snprintf(bak,sizeof bak,"%s.bak",path);
  if(k<0||k>=(int)sizeof bak)return 0;
  if(!CtTeHistoryEncode(h,id,enc,sizeof enc))return 0;
  int r=CtTeMapReadRaw(path,prior);
  if(r<0)return 0;
  if(r==1){
    if(CtTeMapReadRaw(bak,probe)<0)return 0;
    if(!CtTeMapReplace(bak,prior,sizeof prior))return 0;
  }
  return CtTeMapReplace(path,enc,sizeof enc);
}
/* Load map for slot into *h only on full success (transactional).
 * 1 = loaded, 0 = absent, -1 = symlink/dir/size/IO, -2 = magic/CRC, -3 = other identity. */
static inline int CtTeMapLoad(const char* battery,unsigned slot,const uint8_t id[32],CtTeWorldHistory* h){
  char path[4096];uint8_t raw[CT_TE_HISTORY_BYTES];
  if(!h||!CtTeHistoryIdentity(id)||!CtTeMapPath(battery,slot,path,sizeof path))return -1;
  int r=CtTeMapReadRaw(path,raw);
  if(r<=0)return r;
  if(memcmp(raw,"TRM1",4))return -2;
  uint32_t crc=CtTeHistoryCRC(raw,sizeof raw-4);
  for(unsigned i=0;i<4;i++)if(raw[sizeof raw-4+i]!=(uint8_t)(crc>>(8*i)))return -2;
  if(memcmp(raw+4,id,32))return -3;
  return CtTeHistoryDecode(h,id,raw,sizeof raw)?1:-2;
}
#endif
#endif
