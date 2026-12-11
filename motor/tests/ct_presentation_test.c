#include "settings.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
  CtSettings* s = CtSettingsGet();
  assert(CtSettingsLoad(1));
  assert(s->fullscreen == 1 && s->volume == 37 && s->windowScale == 3);
  assert(!s->widescreen && !s->sceneAdjust && !s->fillBottomLines && !s->wideSteamMargins);
  const char* ratios[] = {"16:9","16:10","21:9"};
  char token[32];
  assert(!s->linearFilter && s->renderScale == 1 && !s->interpolate && s->scaleMode == CT_SCALE_FIT);
  assert(s->sync == CT_SYNC_FRAME_PERFECT && !s->instantUploads);
  int checks = 4;
  s->scaleMode = CT_SCALE_INTEGER;
  for (int l=0;l<2;l++) for (int e=1;e<=4;e++) for (int i=0;i<2;i++) for (int o=0;o<2;o++) {
    if (!l && e==1 && !i && !o) continue;
    snprintf(token,sizeof token,"%d,%d,%d,%d",l,e,i,o);
    assert(CtSettingsApplyVideoEffects(s,token));
    assert(s->linearFilter==l && s->renderScale==e && s->interpolate==i &&
           s->scaleMode==(o?CT_SCALE_OVERSCAN:CT_SCALE_INTEGER));
    assert(CtSettingsApplyVideoEffects(s,NULL));
    assert(!s->linearFilter && s->renderScale==1 && !s->interpolate && s->scaleMode==CT_SCALE_INTEGER);
    ++checks;
  }
  const char* bad_effects[] = {"0,1,0,0","2,1,0,0","0,0,0,1","0,5,0,1","0,2,2,1","0,2,1,2","0,2,1,1x","0,2,1"," 0,2,1,1"};
  for (unsigned i=0;i<sizeof bad_effects/sizeof *bad_effects;i++) {
    assert(CtSettingsApplyVideoEffects(s,"1,4,1,1"));
    assert(!CtSettingsApplyVideoEffects(s,bad_effects[i]));
    assert(!s->linearFilter && s->renderScale==1 && !s->interpolate && s->scaleMode==CT_SCALE_INTEGER);
    ++checks;
  }
  assert(CtSettingsApplyVideoEffects(s,"1,4,1,1"));
  for (int i=0;i<3;i++) for (int a=0;a<2;a++) for (int b=0;b<2;b++) {
    snprintf(token,sizeof token,"%s,%d,%d",ratios[i],a,b);
    assert(CtSettingsApplyPresentation(s,token,0));
    assert(s->widescreen==i+1 && s->sceneAdjust==a && s->fillBottomLines==b && !s->wideSteamMargins);
    ++checks;
  }
  assert(CtSettingsApplyPresentation(s,"off,0,1",0) && !s->widescreen && s->fillBottomLines); ++checks;
  assert(CtSettingsApplyPresentation(s,"",1) && s->widescreen==CT_WIDE_16_9 && s->wideSteamMargins); ++checks;
  assert(CtSettingsApplyPresentation(s,"21:9,1,1",1) && s->widescreen==CT_WIDE_21_9 && s->wideSteamMargins); ++checks;
  const char* bad[] = {"off,0,0","off,1,1","16:9,2,0","16:9,0,1x","16:9,0","16:9","16:9,00,1","16:10,1,2"," 16:9,1,0","4:3,0,0",""};
  for (unsigned i=0;i<sizeof bad/sizeof *bad-1;i++) {
    assert(CtSettingsApplyPresentation(s,"16:9,1,1",1));
    assert(!CtSettingsApplyPresentation(s,bad[i],0));
    assert(!s->widescreen && !s->sceneAdjust && !s->fillBottomLines && !s->wideSteamMargins);
    ++checks;
  }
  assert(!CtSettingsApplyPresentation(s,"off,0,1",1)); ++checks;
  assert(CtSettingsApplyPresentation(s,"16:9,1,1",1));
  assert(CtSettingsApplyTiming(s,"free") && s->sync == CT_SYNC_FREE && !s->instantUploads); ++checks;
  assert(CtSettingsSave()); ++checks;
  FILE* f=fopen(CtSettingsPath(),"r"); assert(f);
  char line[512];
  while(fgets(line,sizeof line,f)) {
    assert(strncmp(line,"sync=",5)!=0 && !strstr(line,"instant_sound_uploads=") && !strstr(line,"widescreen=") && !strstr(line,"scene_adjustments=") &&
           !strstr(line,"fill_bottom_lines=") && !strstr(line,"steam_margins=") &&
           !strstr(line,"filter=") && !strstr(line,"render_scale=") && !strstr(line,"interpolation=") && !strstr(line,"scale=overscan"));
  }
  fclose(f); ++checks;
  assert(CtSettingsApplyPresentation(s,NULL,0));
  assert(CtSettingsLoad(1));
  assert(!s->widescreen && !s->sceneAdjust && !s->fillBottomLines && !s->wideSteamMargins);
  assert(s->fullscreen == 1 && s->volume == 37 && s->windowScale == 3); ++checks;
  assert(!s->linearFilter && s->renderScale==1 && !s->interpolate && s->scaleMode==CT_SCALE_INTEGER); ++checks;
  int v=99;
  assert(!CtSettingsApplySceneRules(s,"10,0,0")); ++checks;
  assert(CtSettingsApplyPresentation(s,"16:9,0,0",0));
  assert(CtSettingsApplySceneRules(s,"10,0,0;11,1,1024;12,2,256;13,3,-5"));
  assert(CtSettingsSceneRule(s,10,0,&v) && v==0);
  assert(CtSettingsSceneRule(s,11,1,&v) && v==1024);
  assert(CtSettingsSceneRule(s,12,2,&v) && v==256);
  assert(CtSettingsSceneRule(s,13,3,&v) && v==-5);
  assert(!CtSettingsSceneRule(s,14,3,&v) && v==-5); checks+=5;
  const char* bad_rules[]={"10,0,0;","10,0,0;10,0,0","1024,0,0","1,0,1","1,1,-1","1,2,4097","1,3,129","1,3,0","01,0,0","1,4,0","1,3,+5","1,3,5x"," 1,0,0"};
  for(unsigned i=0;i<sizeof bad_rules/sizeof *bad_rules;++i) {
    assert(CtSettingsApplySceneRules(s,"10,0,0"));
    assert(!CtSettingsApplySceneRules(s,bad_rules[i]));
    assert(s->sceneRuleCount==0 && !CtSettingsSceneRule(s,10,0,&v)); ++checks;
  }
  assert(CtSettingsApplySceneRules(s,"10,0,0"));
  assert(CtSettingsApplyPresentation(s,NULL,0) && !s->sceneRuleCount); ++checks;
  assert(s->sync == CT_SYNC_FRAME_PERFECT && !s->instantUploads); ++checks;
  assert(CtSettingsApplyTiming(s,"instant") && s->sync == CT_SYNC_FRAME_PERFECT && s->instantUploads); ++checks;
  assert(CtSettingsApplyTiming(s,"free") && s->sync == CT_SYNC_FREE && !s->instantUploads); ++checks;
  assert(!CtSettingsApplyTiming(s,"FREE") && s->sync == CT_SYNC_FRAME_PERFECT && !s->instantUploads); ++checks;
  assert(CtSettingsApplyTiming(s,"instant"));
  assert(CtSettingsApplyTiming(s,NULL) && !s->instantUploads && s->sync == CT_SYNC_FRAME_PERFECT); ++checks;
  assert(!CtSettingsApplySideObjects(s,"fixture=on","visual") && !s->sideObjects); ++checks;
  assert(CtSettingsApplyPresentation(s,"16:9,0,0",0));
  assert(CtSettingsApplySideObjects(s,"fixture=on","visual") && s->sideObjects); ++checks;
  assert(!CtSettingsApplySideObjects(s,"fixture=on","bad") && !s->sideObjects); ++checks;
  assert(!CtSettingsApplySideObjects(s,NULL,"visual") && !s->sideObjects); ++checks;
  assert(CtSettingsApplySideObjects(s,"fixture=on","visual"));
  assert(CtSettingsApplySideObjects(s,NULL,NULL) && !s->sideObjects); ++checks;
  assert(CtSettingsApplySideObjects(s,"fixture=on","visual"));
  assert(CtSettingsApplyPresentation(s,NULL,0) && !s->sideObjects); ++checks;
  printf("Presentation: %d controles OK\n", checks);
  return 0;
}
