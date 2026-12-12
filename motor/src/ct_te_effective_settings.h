#ifndef CT_TE_EFFECTIVE_SETTINGS_H
#define CT_TE_EFFECTIVE_SETTINGS_H
/* DEV05.14: canonical digest of the live CtSettings, after all applied
 * profiles. Not an identity for resources, host overrides outside CtSettings,
 * or the launcher. Never hash structure padding, paths or unused entries. */
#include "settings.h"
#include "ct_te_state_store.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
static inline int CtTeSettingsDigest(const CtSettings* s,uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  if(!s||s->sceneRuleCount<0||s->sceneRuleCount>128)return 0;
  const char* end=memchr(s->renderDriver,0,sizeof s->renderDriver);if(!end)return 0;
  size_t driver=(size_t)(end-s->renderDriver);
  /* Fixed schema; new settings require a schema change and explicit review. */
  int values[]={s->fullscreen,s->windowScale,s->scaleMode,s->baseScaleMode,s->aspect,s->scanlines,
    s->linearFilter,s->renderScale,s->interpolate,s->widescreen,s->wideSteamMargins,s->fillBottomLines,
    s->sceneAdjust,s->sideObjects,s->vsync,s->backend,s->musicExternalVolume,s->effectsExternalVolume,
    s->voiceVolume,s->volume,s->mute,s->vozes,s->padStick,s->touchPad,s->touchOpacity,s->touchScale,
    s->sync,s->instantUploads,s->idioma};
  uint8_t b[2048];size_t pos=0;memcpy(b,"TRSCFG01",8);pos=8;
#define PUT(v) do{CtTeStatePut32(b+pos,(uint32_t)(v));pos+=4;}while(0)
  PUT(sizeof values/sizeof values[0]);for(size_t i=0;i<sizeof values/sizeof values[0];i++)PUT(values[i]);
  PUT(CT_BTN_COUNT);PUT(CT_BIND_KEYS);
  for(int i=0;i<CT_BTN_COUNT;i++){for(int j=0;j<CT_BIND_KEYS;j++)PUT(s->keys[i][j]);PUT(s->pad[i]);}
  PUT(driver);memcpy(b+pos,s->renderDriver,driver);pos+=driver;
  /* Rules are a mapping, not an ordered list. Reject duplicate keys and
   * invalid rules; canonicalize by (location,kind) to avoid false mismatch. */
  const CtSceneRule* ordered[128];
  for(int i=0;i<s->sceneRuleCount;i++){
    const CtSceneRule* r=&s->sceneRules[i];
    if(r->loc<0||r->loc>1023||r->kind<0||r->kind>3||
      (r->kind==0&&r->value!=0)||((r->kind==1||r->kind==2)&&(r->value<0||r->value>4096))||
      (r->kind==3&&(r->value< -128||r->value>128||!r->value)))return 0;
    int j=i;while(j>0&&(ordered[j-1]->loc>r->loc||(ordered[j-1]->loc==r->loc&&ordered[j-1]->kind>r->kind))){ordered[j]=ordered[j-1];j--;}
    if(j>0&&ordered[j-1]->loc==r->loc&&ordered[j-1]->kind==r->kind)return 0;
    ordered[j]=r;
  }
  PUT(s->sceneRuleCount);for(int i=0;i<s->sceneRuleCount;i++){PUT(ordered[i]->loc);PUT(ordered[i]->kind);PUT(ordered[i]->value);}
#undef PUT
  CtTeSha256(b,pos,out);return 1;
}
#endif
#endif
