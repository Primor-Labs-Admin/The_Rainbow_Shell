/* No ROM, game resources or personal saves. Component-only synthetic replay. */
#include "ct_te_dynamic.h"
#include "ct_te_state_store.h"
#include <stdio.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void reseal(uint8_t* b,size_t n){CtTeSha256(b+80,n-80,b+48);}
static void world(void){
  CtTeWorldCandidate *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);uint8_t *r=calloc(1,0x20000),*s=calloc(1,0x20000);CHECK(a&&b&&r&&s);
  uint8_t ext[96*64]={1},other[96*64]={1};const uint8_t* refs[2]={other,NULL};
  CtWorldEnter(&a->cam,&a->mover,170,100);CtWorldTilemapBuild(&a->stream,r,&a->cam);
  a->stream.ext[0]=ext;CtWorldTilemapView(&a->stream,r,&a->cam);
  /* A pending column and a pending row, with distinct data, exercise the real NMI consumer. */
  a->stream.stageOff=192;a->stream.nPend=2;
  a->stream.pend[0].bg=0;a->stream.pend[0].addr=0x401;
  a->stream.pend[1].bg=1;a->stream.pend[1].isRow=1;a->stream.pend[1].addr=0x60;a->stream.pend[1].stage=64;
  for(int i=0;i<192;i++)a->stream.staging[i]=(uint8_t)(i*7);
  uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;memcpy(s,r,0x20000);
  CHECK(CtTeWorldCapture(&a->cam,&a->mover,&a->stream,r,0,&p,&n));
  CHECK(CtTeWorldStage(b,p,n,s,0,refs));CHECK(b->stream.view==b->view&&b->stream.ext[0]==other);
  CHECK(!memcmp(a->stream.view,b->view,sizeof b->view));CHECK(CtTeWorldCapture(&b->cam,&b->mover,&b->stream,s,0,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);
  for(int i=1;i<=64;i++){CHECK(!CtTeWorldStage(b,p,n-i,s,0,refs));CHECK(b->stream.nPend==2);}
  CHECK(!CtTeWorldStage(b,p,n,s,1,refs));s[0x100]^=1;CHECK(!CtTeWorldStage(b,p,n,s,0,refs));s[0x100]^=1;
  other[0]^=1;CHECK(!CtTeWorldStage(b,p,n,s,0,refs));other[0]^=1;
  p[n-1]^=1;CHECK(!CtTeWorldStage(b,p,n,s,0,refs));p[n-1]^=1;
  p[84]|=0x80;reseal(p,n);CHECK(!CtTeWorldStage(b,p,n,s,0,refs));p[84]&=0x7f;reseal(p,n);
  /* Real NMI flush; then 64 real mover steps on a synthetic map. */
  CtWorldStreamNmi(&a->stream);CtWorldStreamNmi(&b->stream);
  CHECK(!memcmp(a->stream.tilemap,b->stream.tilemap,sizeof a->stream.tilemap));CHECK(a->stream.tilemap[0][0x401]==0x700);CHECK(a->stream.tilemap[1][0x60]==(uint16_t)((64*7&255)|((65*7&255)<<8)));
  for(int i=0;i<64;i++){
    int dx,dy,ex,ey;CtWorldMoverFrame(&a->mover,r,0,0,0,1,&dx,&dy);CtWorldMoverFrame(&b->mover,s,0,0,0,1,&ex,&ey);
    CHECK(dx==ex&&dy==ey);CtWorldCamFrame(&a->cam,r,dx,dy);CtWorldCamFrame(&b->cam,s,ex,ey);
    CHECK(a->mover.posX==b->mover.posX&&a->mover.posY==b->mover.posY);CHECK(a->cam.bg1h==b->cam.bg1h);
  }
  CHECK(a->mover.posX==170*8+64);a->stream.nPend=9;CHECK(!CtTeWorldCapture(&a->cam,&a->mover,&a->stream,r,0,&q,&m));CHECK(!q&&!m);
  a->stream.nPend=1;a->stream.stageOff=64;a->stream.pend[0].stage=-1;CHECK(!CtTeWorldCapture(&a->cam,&a->mover,&a->stream,r,0,&q,&m));
  free(p);free(a);free(b);free(r);free(s);
}
static int dummy(void* ctx){return ctx!=NULL;}
static void battle(void){
  CtBattleHost *a=calloc(1,sizeof *a),*b=calloc(1,sizeof *b);uint8_t *r=calloc(1,0x20000),*s=calloc(1,0x20000);CHECK(a&&b&&r&&s);
  a->mem=r;a->glb=r+0x10000;a->frame=dummy;a->ctx=a;a->frames=130;a->actActive=1;a->actAttacker=0;a->actTarget=3;a->actTgtN=1;a->actTgtList[0]=3;a->actTgtVal[0]=37;
  a->schedN=1;a->schedAtk[0]=2;a->schedTech[0]=7;a->ascOn=1;a->ascIp[0]=0xCD1234;a->fxObjCmp[0].x=-12;a->popups[0].age=13;a->renderFramesAbs=1;
  a->pcLadderLoop=8;for(int i=0;i<3;i++)a->pcLadderWin[i]=-1;
  r[0x5e30]=17;r[0x10000+0x1ec]=9;memcpy(s,r,0x20000);
  uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;CHECK(CtTeBattleCapture(a,&p,&n));CHECK(CtTeBattleStage(b,p,n,s,s+0x10000));
  CHECK(b->mem==s&&b->glb==s+0x10000&&!b->frame&&!b->ctx);CHECK(b->actTgtVal[0]==37&&b->fxObjCmp[0].x==-12&&b->ascIp[0]==0xCD1234);CHECK(CtBattleRenderClock(b)==130);
  CHECK(CtTeBattleCapture(b,&q,&m));CHECK(n==m&&!memcmp(p,q,n));free(q);
  for(int i=1;i<=64;i++){CHECK(!CtTeBattleStage(b,p,n-i,s,s+0x10000));CHECK(b->frames==130);}
  s[0x5e30]^=1;CHECK(!CtTeBattleStage(b,p,n,s,s+0x10000));s[0x5e30]^=1;s[0x101ec]^=1;CHECK(!CtTeBattleStage(b,p,n,s,s+0x10000));s[0x101ec]^=1;
  p[n-1]^=1;CHECK(!CtTeBattleStage(b,p,n,s,s+0x10000));p[n-1]^=1;
  /* Real ladder frame tick with all seats disarmed, not a full fight. */
  for(int i=0;i<8;i++){CtBattlePcLadderTick(a);CtBattlePcLadderTick(b);CHECK(a->pcLadderLoop==b->pcLadderLoop&&a->pcLadderTick==b->pcLadderTick);CHECK(!memcmp(r,s,0x20000));}
  a->schedN=4;CHECK(!CtTeBattleCapture(a,&q,&m));CHECK(!q&&!m);free(p);free(a);free(b);free(r);free(s);
}
static void module_globals(void){
  uint8_t *r=calloc(1,0x20000),*p=NULL,*q=NULL;size_t n=0,m=0;CHECK(r);
  CtWorldStream stream={0};CtWorldCam cam={0};CtTeWorldPass a={0},b={0};
  /* Observe actual NMI latches; restore suspended pass and OAM metadata
     into this isolated process, then let the real consumer continue. */
  CtWorldHdmaSet(2,0x40,0x27,0x8a42);r[0x4a]=4;r[0x3b]=21;r[0x3c]=222;
  CtWorldAmbientFrame(r,&cam,&stream);CtTeWorldPassGet(&a);CHECK(CtTeWorldPassValid(&a));CHECK(a.nmi[1]==21&&a.nmi[2]==222);
  a.suspendNmis=3;a.resumeBlock=0x1b30;a.wideN=1;a.wide[0].key=17;a.wide[0].x=-12;a.shown[5]=1;
  CHECK(CtTeWorldPassPack(&a,r,&p,&n));CHECK(CtTeWorldPassStage(&b,p,n,r));CHECK(b.resumeBlock==0x1b30&&b.wide[0].x==-12);
  CHECK(CtTeWorldPassPack(&b,r,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);
  for(int i=1;i<=32;i++)CHECK(!CtTeWorldPassStage(&b,p,n-i,r));r[0]^=1;CHECK(!CtTeWorldPassStage(&b,p,n,r));r[0]^=1;
  /* A recomputed digest must not authorize invalid block alignment. */
  p[84]^=1;reseal(p,n);CHECK(!CtTeWorldPassStage(&b,p,n,r));free(p);p=NULL;
  CHECK(CtTeWorldPassInstall(&b,&stream));CHECK(CtWorldTakePassSuspend()==3);CHECK(CtWorldObjShown(0x0b30+5*64));
  const CtWorldPiece* wide=NULL;CHECK(CtWorldOamWide(&wide)==1&&wide[0].x==-12);
  b.resumeBlock=0x1b31;CHECK(!CtTeWorldPassInstall(&b,&stream));b.resumeBlock=0x1b30;
  r[0x4a]=1;CtWorldAmbientFrame(r,&cam,&stream);uint8_t en,wh0,wh1;CtWorldNmiLatch(&en,&wh0,&wh1);CHECK(en==4&&wh0==21&&wh1==222);
  CtWorldAmbientFrame(r,&cam,&stream);CtWorldNmiLatch(&en,&wh0,&wh1);CHECK(en==1);
  CtTeBattleDma *d=calloc(1,sizeof *d),*e=calloc(1,sizeof *e);CHECK(d&&e);
  d->on=1;d->nstep=1;d->step=1;d->palStep=1;d->gate=1;d->lastOn=1;d->lastWhich=1;d->lastPhase=1;d->nDma=1;
  d->steps[0].vw=0x2200;d->steps[0].n=1024;d->steps[0].pkt=2;d->steps[0].off=0x400;
  d->dma[0].vw=0x2200;d->dma[0].n=1024;d->dma[0].pkt=2;d->dma[0].off=0x400;d->packet[2][0x400]=0xA9;d->packet[2][0x7ff]=0x73;
  CHECK(CtTeBattleDmaPack(d,r,r+0x10000,&p,&n));CHECK(CtTeBattleDmaStage(e,p,n,r,r+0x10000));
  CHECK(CtTeBattleDmaPack(e,r,r+0x10000,&q,&m));CHECK(m==n&&!memcmp(p,q,n));free(q);
  for(int i=1;i<=32;i++)CHECK(!CtTeBattleDmaStage(e,p,n-i,r,r+0x10000));
  CHECK(CtTeBattleDmaInstall(e));memset(e,0,sizeof *e);CHECK(CtTeBattleDmaGet(e));CHECK(e->dma[0].pkt==2&&e->dma[0].off==0x400);
  /* Real DMA consumer sees the reconstructed packet, not the old pointer. */
  int vw=0,nb=0;const uint8_t* bytes=NULL;CHECK(CtBattleBgDmaTake(&vw,&bytes,&nb));CHECK(vw==0x2200&&nb==1024&&bytes[0]==0xa9&&bytes[1023]==0x73);CHECK(!CtBattleBgDmaTake(&vw,&bytes,&nb));
  e->dma[0].off=0x1000;CHECK(!CtTeBattleDmaInstall(e));e->dma[0].off=0x400;e->dma[0].pkt=5;CHECK(!CtTeBattleDmaInstall(e));
  free(d);free(e);free(p);free(r);
}
int main(void){world();battle();module_globals();printf("DEV05.8 dynamic components: %u checks passed\n",checks);return 0;}
