#ifndef CT_TE_SAVE_PREVIEW_H
#define CT_TE_SAVE_PREVIEW_H
/* Local, fixed-size preview of the frozen field before a successful SRAM save.
 * Header and pixels are replaced atomically. No ROM assets are distributed. */
#include "ct_path_abs.h"
#include "ct_te_r14.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_PREVIEW_W 256
#define CT_TE_PREVIEW_H 224
#define CT_TE_PREVIEW_RGB (CT_TE_PREVIEW_W*CT_TE_PREVIEW_H*3u)
#define CT_TE_PREVIEW_HEAD 72u
static inline int CtTeSavePreviewPath(const char* battery,int slot,char* out,size_t cap){
  if(!battery||!CT_PATH_IS_ABS(battery)||slot<0||slot>2||!out||!cap)return 0;
  int n=snprintf(out,cap,"%s.preview.slot%d",battery,slot);
  return n>0&&(size_t)n<cap;
}
static inline int CtTeSavePreview(const char* battery,int slot,const uint8_t* sram,size_t len,const uint8_t* rgb,int w,int h){
  char path[4096];struct stat st;uint8_t identity[32];
  if(!rgb||w!=CT_TE_PREVIEW_W||h!=CT_TE_PREVIEW_H||!CtTeSavePreviewPath(battery,slot,path,sizeof path)||
     !CtTeMapSlotIdentity(sram,len,(unsigned)slot,identity))return 0;
  if(lstat(path,&st)==0){if(!S_ISREG(st.st_mode)||st.st_uid!=geteuid())return 0;}else if(errno!=ENOENT)return 0;
  size_t n=CT_TE_PREVIEW_HEAD+CT_TE_PREVIEW_RGB;
  uint8_t* payload=malloc(n);if(!payload)return 0;
  memcpy(payload,"TRSPREV1",8);memcpy(payload+8,identity,32);
  CtTeSha256(rgb,CT_TE_PREVIEW_RGB,payload+40);
  memcpy(payload+CT_TE_PREVIEW_HEAD,rgb,CT_TE_PREVIEW_RGB);
  int ok=CtSramReplace(path,payload,n);free(payload);return ok;
}
#endif
#endif
