#include "ct_te_dynamic.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
/* Explicit member encoding (same-build native integer sizes); no pointers
 * or struct padding. The outer envelope must bind build and resources. */
#define HEADER 80u
#define LIMIT (1024u*1024u)
typedef struct { uint8_t* p; size_t n,off; int read,ok; } Wire;
static void field(Wire* w,void* p,size_t n){
  if(!w->ok||n>w->n-w->off){w->ok=0;return;}
  if(w->read)memcpy(p,w->p+w->off,n);else if(w->p)memcpy(w->p+w->off,p,n);
  w->off+=n;
}
static int seal(const char magic[8],const uint8_t ramhash[32],Wire* w,uint8_t** out,size_t* len){
  if(!w->ok||w->off!=w->n){free(w->p);return 0;}
  memcpy(w->p,magic,8);CtTeStatePut32(w->p+8,1);CtTeStatePut32(w->p+12,(uint32_t)(w->n-HEADER));
  memcpy(w->p+16,ramhash,32);CtTeSha256(w->p+HEADER,w->n-HEADER,w->p+48);
  *out=w->p;*len=w->n;return 1;
}
static int openwire(const uint8_t* b,size_t n,const char magic[8],const uint8_t ramhash[32],Wire* w){
  uint8_t h[32];if(!b||n<HEADER||n>LIMIT||memcmp(b,magic,8)||CtTeStateU32(b+8)!=1||CtTeStateU32(b+12)!=n-HEADER||memcmp(b+16,ramhash,32))return 0;
  CtTeSha256(b+HEADER,n-HEADER,h);if(memcmp(h,b+48,32))return 0;
  *w=(Wire){(uint8_t*)b,n,HEADER,1,1};return 1;
}
static int allocwire(Wire* w,size_t n){if(n>LIMIT||n<HEADER)return 0;uint8_t* b=calloc(1,n);if(!b)return 0;*w=(Wire){b,n,HEADER,0,1};return 1;}
static void worldfields(Wire* w,CtTeWorldCandidate* c,uint32_t* era,uint8_t* flags,uint8_t extHash[2][32]){
#define F(x) field(w,&(x),sizeof(x))
  F(*era);F(*flags);F(extHash[0]);F(extHash[1]);
  F(c->cam.bg1h);F(c->cam.bg2h);F(c->cam.bg1v);F(c->cam.bg2v);F(c->cam.bg3h);F(c->cam.bg3v);F(c->cam.bg3ctr);
  F(c->cam.pendDx);F(c->cam.pendDy);F(c->cam.leadDx);F(c->cam.leadDy);F(c->cam.leadStore);F(c->cam.bg3drInit);
  F(c->cam.bg3fx);F(c->cam.bg3fy);F(c->cam.waveInit);F(c->cam.bg3hLineOn);F(c->cam.wavePhase);F(c->cam.waveTop);F(c->cam.bg3hLine);
  F(c->mover.posX);F(c->mover.posY);F(c->mover.velX);F(c->mover.velY);F(c->mover.probeX);F(c->mover.probeY);F(c->mover.phase);F(c->mover.moving);
  F(c->stream.tilemap);F(c->stream.e3);F(c->stream.e7);F(c->stream.staging);F(c->stream.stageOff);F(c->stream.nPend);
  if(c->stream.nPend<0||c->stream.nPend>8){w->ok=0;return;}
  for(int i=0;i<c->stream.nPend;i++){F(c->stream.pend[i].bg);F(c->stream.pend[i].isRow);F(c->stream.pend[i].addr);F(c->stream.pend[i].stage);}
  if(*flags&1)F(c->view);
#undef F
}
static int worldvalid(const CtTeWorldCandidate* c){
  const CtWorldCam* a=&c->cam;const CtWorldMover* m=&c->mover;const CtWorldStream* s=&c->stream;
  if(a->bg1h>=1536||a->bg2h>=1536||a->bg1v>=1024||a->bg2v>=1024||a->leadStore<0||a->leadStore>1||
     m->posX>=1536||m->probeX>=1536||m->posY>=1024||m->probeY>=1024||(m->phase!=1&&m->phase!=2)||
     (m->moving!=0&&m->moving!=0x80)||m->velX< -1||m->velX>1||m->velY< -1||m->velY>1||
     s->stageOff<0||s->stageOff>1024||(s->stageOff%64)||s->nPend<0||s->nPend>8)return 0;
  for(int i=0;i<2;i++)if(s->e3[i]>=192||s->e7[i]>=128)return 0;
  for(int i=0;i<s->nPend;i++){
    int bg=s->pend[i].bg,row=s->pend[i].isRow,addr=s->pend[i].addr,off=s->pend[i].stage,bytes=row?128:64;
    if(bg>1||row>1||off<0||off%64||off>s->stageOff-bytes||
       (row?(addr>=0x400||addr%32):!((addr<32)||(addr>=0x400&&addr<0x420))))return 0;
  }return 1;
}
int CtTeWorldCapture(const CtWorldCam* cam,const CtWorldMover* mv,const CtWorldStream* stream,const uint8_t* ram,unsigned era,uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;if(!cam||!mv||!stream||!ram||era>7)return 0;
  CtTeWorldCandidate* c=calloc(1,sizeof *c);if(!c)return 0;c->cam=*cam;c->mover=*mv;c->stream=*stream;
  uint8_t flags=0,hashes[2][32]={{0}},rh[32];uint32_t e=era;
  if(stream->view){flags|=1;memcpy(c->view,stream->view,sizeof c->view);}
  for(int i=0;i<2;i++)if(stream->ext[i]){flags|=(2u<<i);CtTeSha256(stream->ext[i],96*64,hashes[i]);}
  Wire count={NULL,LIMIT,HEADER,0,1},w;int ok=0;
  if(worldvalid(c)){worldfields(&count,c,&e,&flags,hashes);if(count.ok&&allocwire(&w,count.off)){
    worldfields(&w,c,&e,&flags,hashes);CtTeSha256(ram,0x20000,rh);ok=seal("TRSWLD01",rh,&w,out,len);}}
  free(c);return ok;
}
int CtTeWorldStage(CtTeWorldCandidate* dst,const uint8_t* b,size_t n,const uint8_t* ram,unsigned era,const uint8_t* ext[2]){
  if(!dst||!ram||era>7||!ext)return 0;uint8_t rh[32];CtTeSha256(ram,0x20000,rh);Wire w;
  if(!openwire(b,n,"TRSWLD01",rh,&w))return 0;
  CtTeWorldCandidate* c=calloc(1,sizeof *c);if(!c)return 0;uint32_t e=0;uint8_t flags=0,hashes[2][32];
  worldfields(&w,c,&e,&flags,hashes);int ok=w.ok&&w.off==n&&e==era&&!(flags&~7u)&&worldvalid(c);
  for(int i=0;ok&&i<2;i++){
    uint8_t expected[32]={0};if(ext[i])CtTeSha256(ext[i],96*64,expected);
    if(!!ext[i]!=!!(flags&(2u<<i))||memcmp(expected,hashes[i],32))ok=0;
  }
  if(ok){*dst=*c;dst->stream.view=(flags&1)?dst->view:NULL;dst->stream.ext[0]=ext[0];dst->stream.ext[1]=ext[1];}
  free(c);return ok;
}
static void battlefields(Wire* w,CtBattleHost* h){
#define CT_DYN_FIELD(x) field(w,&h->x,sizeof h->x);
#include "ct_te_battle_fields.inc"
#undef CT_DYN_FIELD
}
static int battlevalid(const CtBattleHost* h){
#define COUNT(x,a) (h->x>=0&&(size_t)h->x<=sizeof h->a/sizeof h->a[0])
  if(h->frames<0||!COUNT(actTgtN,actTgtList)||!COUNT(schedN,schedAtk)||!COUNT(rewDropN,rewDrops)||
     !COUNT(dropPendN,dropPend)||!COUNT(charmPendN,charmPend)||!COUNT(resultN,resultKind)||
     !COUNT(aiTurnTgtN,aiTurnTgtList)||!COUNT(mvPendTgtN,mvPendTgtList)||!COUNT(techListN,techListId))return 0;
#undef COUNT
  /* Other indices and mode relationships require the full host validator.
   * This routine never authorizes CtBattleTick. */
  return 1;
}
static void battleram(const uint8_t* mem,const uint8_t* glb,uint8_t hash[32]){
  uint8_t h[64];CtTeSha256(mem,0x10000,h);CtTeSha256(glb,0x200,h+32);CtTeSha256(h,sizeof h,hash);
}
int CtTeBattleCapture(const CtBattleHost* h,uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;if(!h||!h->mem||!h->glb||!battlevalid(h))return 0;
  CtBattleHost c=*h;Wire count={NULL,LIMIT,HEADER,0,1},w;uint8_t rh[32];battlefields(&count,&c);
  if(!count.ok||!allocwire(&w,count.off))return 0;battlefields(&w,&c);battleram(h->mem,h->glb,rh);return seal("TRSBAT01",rh,&w,out,len);
}
int CtTeBattleStage(CtBattleHost* dst,const uint8_t* b,size_t n,uint8_t* mem,uint8_t* glb){
  if(!dst||!mem||!glb)return 0;uint8_t rh[32];battleram(mem,glb,rh);Wire w;if(!openwire(b,n,"TRSBAT01",rh,&w))return 0;
  CtBattleHost c;memset(&c,0,sizeof c);battlefields(&w,&c);if(!w.ok||w.off!=n||!battlevalid(&c))return 0;
  c.mem=mem;c.glb=glb;*dst=c;return 1;
}
/* The global-module records are kept separate from their host records until
 * the transaction coordinator can stage both along with every other codec. */
static void passfields(Wire* w,CtTeWorldPass* d){
#define F(x) field(w,&d->x,sizeof d->x)
  F(suspendNmis);F(resumeBlock);F(gaugeSound);F(nmi);
  for(int i=0;i<8;i++){F(hdma[i].dmap);F(hdma[i].bbad);F(hdma[i].tbl);}
  F(shownDesc);F(shown);F(nodeBlk);F(oamKey);F(oamPos);F(wideN);
  if(d->wideN<0||d->wideN>CT_OW_WIDE_MAX){w->ok=0;return;}
  for(int i=0;i<d->wideN;i++){F(wide[i].x);F(wide[i].y);F(wide[i].word);F(wide[i].size);F(wide[i].key);F(wide[i].ox);F(wide[i].oy);}
  F(wideBlk);F(wideFlies);
#undef F
}
int CtTeWorldPassPack(const CtTeWorldPass* d,const uint8_t* ram,uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;if(!ram||!CtTeWorldPassValid(d))return 0;
  CtTeWorldPass c=*d;uint8_t rh[32];Wire count={NULL,LIMIT,HEADER,0,1},w;passfields(&count,&c);
  if(!count.ok||!allocwire(&w,count.off))return 0;passfields(&w,&c);CtTeSha256(ram,0x20000,rh);return seal("TRSOWP01",rh,&w,out,len);
}
int CtTeWorldPassStage(CtTeWorldPass* d,const uint8_t* b,size_t n,const uint8_t* ram){
  if(!d||!ram)return 0;uint8_t rh[32];CtTeSha256(ram,0x20000,rh);Wire w;
  if(!openwire(b,n,"TRSOWP01",rh,&w))return 0;CtTeWorldPass c;memset(&c,0,sizeof c);passfields(&w,&c);
  if(!w.ok||w.off!=n||!CtTeWorldPassValid(&c))return 0;*d=c;return 1;
}
static void dmafields(Wire* w,CtTeBattleDma* d){
#define F(x) field(w,&d->x,sizeof d->x)
  F(on);F(step);F(nstep);F(palStep);F(gate);F(nDma);
  if(d->nstep<0||d->nstep>24||d->nDma<0||d->nDma>4){w->ok=0;return;}
  for(int i=0;i<d->nstep;i++){F(steps[i].vw);F(steps[i].n);F(steps[i].pkt);F(steps[i].off);}
  for(int i=0;i<d->nDma;i++){F(dma[i].vw);F(dma[i].n);F(dma[i].pkt);F(dma[i].off);}
  F(packet);F(lastOn);F(lastWhich);F(lastPhase);F(lastTime);F(lastSwap);F(lastWait);
#undef F
}
int CtTeBattleDmaPack(const CtTeBattleDma* d,const uint8_t* mem,const uint8_t* glb,uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;if(!mem||!glb||!CtTeBattleDmaValid(d))return 0;
  CtTeBattleDma c=*d;Wire count={NULL,LIMIT,HEADER,0,1},w;uint8_t rh[32];dmafields(&count,&c);
  if(!count.ok||!allocwire(&w,count.off))return 0;dmafields(&w,&c);battleram(mem,glb,rh);return seal("TRSDMA01",rh,&w,out,len);
}
int CtTeBattleDmaStage(CtTeBattleDma* d,const uint8_t* b,size_t n,const uint8_t* mem,const uint8_t* glb){
  if(!d||!mem||!glb)return 0;uint8_t rh[32];battleram(mem,glb,rh);Wire w;if(!openwire(b,n,"TRSDMA01",rh,&w))return 0;
  CtTeBattleDma c;memset(&c,0,sizeof c);dmafields(&w,&c);if(!w.ok||w.off!=n||!CtTeBattleDmaValid(&c))return 0;*d=c;return 1;
}
static void queuefields(Wire* w,CtTeBattleQueues* q){
#define F(x) field(w,&q->x,sizeof q->x)
  F(scriptN);F(scriptDefer);F(deathN);F(earlyScan);F(ctrStashed);F(earlyDeath);
  if(q->scriptN<0||q->scriptN>8||q->deathN<0||q->deathN>8){w->ok=0;return;}
  for(int i=0;i<q->scriptN;i++)F(script[i]);
  for(int i=0;i<q->deathN;i++)F(death[i]);
  if(q->ctrStashed)F(counter);
#undef F
}
int CtTeBattleQueuesPack(const CtTeBattleQueues* q,const uint8_t* mem,const uint8_t* glb,uint8_t** out,size_t* len){
  if(!out||!len)return 0;*out=NULL;*len=0;if(!mem||!glb||!CtTeBattleQueuesValid(q))return 0;
  CtTeBattleQueues c=*q;uint8_t rh[32];Wire count={NULL,LIMIT,HEADER,0,1},w;queuefields(&count,&c);
  if(!count.ok||!allocwire(&w,count.off))return 0;queuefields(&w,&c);battleram(mem,glb,rh);return seal("TRSQUE01",rh,&w,out,len);
}
int CtTeBattleQueuesStage(CtTeBattleQueues* q,const uint8_t* b,size_t n,const uint8_t* mem,const uint8_t* glb){
  if(!q||!mem||!glb)return 0;uint8_t rh[32];battleram(mem,glb,rh);Wire w;if(!openwire(b,n,"TRSQUE01",rh,&w))return 0;
  CtTeBattleQueues c={0};queuefields(&w,&c);if(!w.ok||w.off!=n||!CtTeBattleQueuesValid(&c))return 0;*q=c;return 1;
}
#endif
