#ifndef CT_TE_STAGE_H
#define CT_TE_STAGE_H
#include "ct_vm.h"
#include "ct_te_dynamic.h"
#include "audio.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* A partial internal transaction, deliberately NOT TRSCOMP1 or TRSSTATE.
 * This is a development harness for real codecs. It cannot authorize a
 * gameplay resume. Caller supplies a detached scene built in isolation;
 * the coordinator consumes that scene on success AND failure. No global
 * install is done here. Candidate memory and pointers are owned until free. */
#define CT_TE_STAGE_COUNT 6u
#define CT_TE_STAGE_HEADER (84u+4u*CT_TE_STAGE_COUNT)
typedef struct {
  CtScene* scene;
  double player[4];
  CtTeWorldCandidate world;
  CtTeWorldPass pass;
  CtBattleHost battle;
  CtTeBattleDma dma;
  CtTeBattleQueues queues;
} CtTeStage;
int CtTeStageCapture(const CtTeStage*,unsigned era,const uint8_t id[32],uint8_t** out,size_t* len);
CtTeStage* CtTeStageRestore(CtScene* detached,const uint8_t* data,size_t len,unsigned era,const uint8_t* ext[2],const uint8_t id[32]);
/* Preferred restore entry: creates the detached VM from trusted local bytecode.
 * Location must come from the verified resource selection, not an arbitrary script. */
CtTeStage* CtTeStageRestoreFromScript(const uint8_t* raw,int rawLen,unsigned location,
    const uint8_t* data,size_t len,unsigned era,const uint8_t* ext[2],const uint8_t id[32]);
void CtTeStageFree(CtTeStage*);
/* DEV05.11: seven-component, diagnostic-only transaction. TRSSTG01 remains
 * readable by its existing API; TRSSTG02 additionally requires native audio.
 * The returned pair owns both candidates; no live subsystem is installed. */
#define CT_TE_STAGE_AUDIO_HEADER 92u
typedef struct { CtTeStage* state; CtTeAudioStage* audio; } CtTeStageAudio;
int CtTeStageCaptureWithAudio(const CtTeStage*,const CtAudio*,unsigned era,
    const uint8_t id[32],uint8_t** out,size_t* len);
CtTeStageAudio* CtTeStageRestoreWithAudioFromScript(const uint8_t* raw,int rawLen,
    unsigned location,const uint8_t* data,size_t len,unsigned era,
    const uint8_t* ext[2],const uint8_t id[32],const CtAudio* liveAudio);
void CtTeStageAudioFree(CtTeStageAudio*);

/* Live frame-boundary diagnostic: capture scene + native audio, stage into
 * unpublished objects and verify scene recapture. Never writes files or
 * installs the candidate. 1 = passed, 0 = refused/failure. */
int CtTeProbeSceneAudio(CtScene* live,const double player[4],const CtAudio* audio,
    const uint8_t* raw,int rawLen,unsigned location,const uint8_t id[32]);
#endif
#endif
