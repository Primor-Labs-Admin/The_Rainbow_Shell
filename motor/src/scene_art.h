#ifndef CT_SCENE_ART_H
#define CT_SCENE_ART_H
#include "seq_pic.h"
#include "ct_seq_image.h"
#include "ct_seq_horizon.h"
// Generic two-layer horizon compositor; no stage, map or palette defaults.
int CtSceneHorizon(const CtSeqPic* p,int layer,int* mx,int my,int pri);
void CtSceneHorizonSet(const CtSeqHorizon* rule,int useResource);
int CtSceneImage(const CtSeqPic* p,int layer,int* mx,int my,int pri);
void CtSceneImageSet(const CtSeqImage* rule,int useResource);
#endif
