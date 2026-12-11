#ifndef CT_TE_NATIVE_VISUAL_H
#define CT_TE_NATIVE_VISUAL_H
/* R65 native presets; explicit Abalone session only. No commercial assets. */
#include "settings.h"
#include "vis25d.h"
#include <string.h>
static inline int CtTeNativeEffects(CtSettings* s,const char* token){
  if(!s||!token)return 0;
  CtSettings next=*s;const char* effect=NULL;char v[8]={0};
  if(!strcmp(token,"original")||!strcmp(token,"mmpx"))effect=NULL;
  else if(!strcmp(token,"scanlines"))effect="0,1,0,0,1";
  else if(!strcmp(token,"crt_mask"))effect="0,3,0,0,2";
  else if(!strcmp(token,"lcd_mask"))effect="0,3,0,0,3";
  else if(strlen(token)==6&&token[0]=='v'&&token[1]>='1'&&token[1]<='4'&&token[2]=='_'&&
    (token[3]=='0'||token[3]=='1')&&(token[4]=='0'||token[4]=='1')&&(token[5]=='0'||token[5]=='1')){
    if(!strcmp(token,"v1_000"))effect=NULL;
    else {v[0]=token[3];v[1]=',';v[2]=token[1];v[3]=',';v[4]=token[4];v[5]=',';v[6]=token[5];effect=v;}
  }else return 0;
  if(!CtSettingsApplyVideoEffects(&next,effect))return 0;
  *s=next;return 1;
}
static inline const char* CtTeNativeWideProfile(const char* token){
  if(!token)return NULL;
  if(!strcmp(token,"16:9"))return "16:9,0,0";
  if(!strcmp(token,"16:10"))return "16:10,0,0";
  if(!strcmp(token,"21:9"))return "21:9,0,0";
  return NULL;
}
static inline const char* CtTeNativeDepthProfile(const char* token){
  if(!token)return NULL;
  if(!strcmp(token,"leve"))return "8,5,55,72,20,25,8,48,62,80,8,8,10,12,12";
  if(!strcmp(token,"luz"))return "12,8,100,70,20,35,12,45,60,76,12,20,24,25,35";
  return NULL;
}
#endif
