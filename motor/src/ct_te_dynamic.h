#ifndef CT_TE_DYNAMIC_H
#define CT_TE_DYNAMIC_H
/* Same-build internal components. NOT a complete restorable session. */
#include <stddef.h>
#include <stdint.h>
#include "battle.h"
#include "world.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Candidate owns view. Do not copy by value after staging. */
typedef struct { CtWorldCam cam; CtWorldMover mover; CtWorldStream stream; uint16_t view[2][CT_WORLD_VIEW_W*32]; } CtTeWorldCandidate;
int CtTeWorldCapture(const CtWorldCam*,const CtWorldMover*,const CtWorldStream*,const uint8_t* wram,unsigned era,uint8_t** out,size_t* len);
int CtTeWorldStage(CtTeWorldCandidate*,const uint8_t*,size_t,const uint8_t* wram,unsigned era,const uint8_t* ext[2]);
/* Rebind to candidate WRAM; callbacks are not serialized. */
int CtTeBattleCapture(const CtBattleHost*,uint8_t** out,size_t* len);
int CtTeBattleStage(CtBattleHost*,const uint8_t*,size_t,uint8_t* mem,uint8_t* glb);
/* Module-global staging. Install only after the future host has validated
 * every component; test harness may install into an isolated process. */
typedef struct {
  int suspendNmis,resumeBlock,gaugeSound;
  uint8_t nmi[3];
  struct {uint8_t dmap,bbad;uint16_t tbl;} hdma[8];
  uint16_t shownDesc[64];uint8_t shown[64];int16_t nodeBlk[64];
  int oamKey[128];int16_t oamPos[128][2];
  int wideN;CtWorldPiece wide[CT_OW_WIDE_MAX];
  uint8_t wideBlk[64][64],wideFlies[64];
} CtTeWorldPass;
void CtTeWorldPassGet(CtTeWorldPass*);
int CtTeWorldPassValid(const CtTeWorldPass*);
int CtTeWorldPassInstall(const CtTeWorldPass*,CtWorldStream*);
int CtTeWorldPassPack(const CtTeWorldPass*,const uint8_t* wram,uint8_t** out,size_t* len);
int CtTeWorldPassStage(CtTeWorldPass*,const uint8_t*,size_t,const uint8_t* wram);
typedef struct {
  int on,step,nstep,palStep,gate,nDma;
  struct {int vw,n,pkt,off;} steps[24],dma[4];
  uint8_t packet[5][0x1000];
  int lastOn,lastWhich,lastPhase,lastTime,lastSwap,lastWait;
} CtTeBattleDma;
int CtTeBattleDmaGet(CtTeBattleDma*);
int CtTeBattleDmaValid(const CtTeBattleDma*);
int CtTeBattleDmaInstall(const CtTeBattleDma*);
int CtTeBattleDmaPack(const CtTeBattleDma*,const uint8_t* mem,const uint8_t* glb,uint8_t** out,size_t* len);
int CtTeBattleDmaStage(CtTeBattleDma*,const uint8_t*,size_t,const uint8_t* mem,const uint8_t* glb);
/* Pending sound and reactive-counter queues. Not the whole battle module. */
typedef struct {
  int scriptN,scriptDefer,deathN,earlyScan,ctrStashed;
  uint8_t script[8][4],death[8];
  int earlyDeath[8],counter[4][8];
} CtTeBattleQueues;
int CtTeBattleQueuesValid(const CtTeBattleQueues*);
int CtTeBattleQueuesGet(CtTeBattleQueues*);
int CtTeBattleQueuesInstall(const CtTeBattleQueues*);
int CtTeBattleQueuesPack(const CtTeBattleQueues*,const uint8_t* mem,const uint8_t* glb,uint8_t** out,size_t* len);
int CtTeBattleQueuesStage(CtTeBattleQueues*,const uint8_t*,size_t,const uint8_t* mem,const uint8_t* glb);
#endif
#endif
