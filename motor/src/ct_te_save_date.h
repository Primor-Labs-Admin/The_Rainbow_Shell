#ifndef CT_TE_SAVE_DATE_H
#define CT_TE_SAVE_DATE_H
/* Optional metadata only. Never edits the battery; bind the timestamp to the slot bytes. */
#include "ct_te_r14.h"
#include <time.h>
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#define CT_TE_DATE_BYTES 56
static inline int CtTeSaveDatePath(const char* battery,int slot,char* out,size_t cap){
  if(!battery||!CT_PATH_IS_ABS(battery)||slot<0||slot>2||!out||!cap)return 0;
  int n=snprintf(out,cap,"%s.date.slot%d",battery,slot);
  return n>0&&(size_t)n<cap;
}
static inline int CtTeSaveDateFormatValid(const uint8_t* d){
  for(int i=0;i<16;i++){
    int sep=i==2||i==5?'/':i==10?' ':i==13?':':0;
    if(sep?d[i]!=sep:(d[i]<'0'||d[i]>'9'))return 0;
  }
  int day=(d[0]-'0')*10+d[1]-'0',mon=(d[3]-'0')*10+d[4]-'0';
  int year=(d[6]-'0')*1000+(d[7]-'0')*100+(d[8]-'0')*10+d[9]-'0';
  int hour=(d[11]-'0')*10+d[12]-'0',min=(d[14]-'0')*10+d[15]-'0';
  if(year<1970||mon<1||mon>12||hour>23||min>59)return 0;
  static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
  int limit=days[mon-1]+(mon==2&&year%4==0&&(year%100!=0||year%400==0));
  return day>=1&&day<=limit;
}
static inline int CtTeSaveDateStoreAt(const char* battery,int slot,const uint8_t* sram,size_t len,const char* date){
  char path[4096];struct stat st;uint8_t payload[CT_TE_DATE_BYTES];
  if(!date||strlen(date)!=16||!CtTeSaveDateFormatValid((const uint8_t*)date)||
     !CtTeSaveDatePath(battery,slot,path,sizeof path)||!CtTeMapSlotIdentity(sram,len,(unsigned)slot,payload+8))return 0;
  if(lstat(path,&st)==0){if(!S_ISREG(st.st_mode)||st.st_uid!=geteuid())return 0;}else if(errno!=ENOENT)return 0;
  memcpy(payload,"TRSDATE1",8);memcpy(payload+40,date,16);
  return CtSramReplace(path,payload,sizeof payload);
}
static inline int CtTeSaveDateStore(const char* battery,int slot,const uint8_t* sram,size_t len){
  time_t now=time(NULL);struct tm* local=localtime(&now);char date[17];
  return local&&strftime(date,sizeof date,"%d/%m/%Y %H:%M",local)==16&&CtTeSaveDateStoreAt(battery,slot,sram,len,date);
}
static inline int CtTeSaveDateRead(const char* battery,int slot,const uint8_t* sram,size_t len,char out[17]){
  char path[4096];uint8_t data[CT_TE_DATE_BYTES],id[32];
  out[0]=0;
  if(!CtTeSaveDatePath(battery,slot,path,sizeof path)||!CtTeMapSlotIdentity(sram,len,(unsigned)slot,id)||
     CtSramRead(path,data,sizeof data)!=1||memcmp(data,"TRSDATE1",8)||memcmp(data+8,id,32)||!CtTeSaveDateFormatValid(data+40))return 0;
  memcpy(out,data+40,16);out[16]=0;return 1;
}
#endif
#endif
