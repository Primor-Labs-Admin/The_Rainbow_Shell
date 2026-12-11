/* DEV05.9: actual six-codec transaction, with synthetic data only. */
#include "ct_te_stage.h"
#include "ct_te_state_store.h"
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static uint8_t raw[34]={1};
static CtScene* detached(void){CtScene* s=CtSceneCreate(raw,sizeof raw,NULL,0);CHECK(s);CtSceneMem7E(s)[0x100]=42;return s;}
static void reseal(uint8_t* p,size_t n){memset(p+52,0,32);uint8_t h[32];CtTeSha256(p,n,h);memcpy(p+52,h,32);}
static CtTeStage* sample(void){
  CtTeStage* s=calloc(1,sizeof *s);CHECK(s);s->scene=detached();uint8_t* ram=CtSceneMem7E(s->scene);
  ram[0x2400]=88;ram[0x10000+0x1ec]=13;s->player[0]=42.5;s->player[1]=91.25;s->player[3]=2;
  CtWorldEnter(&s->world.cam,&s->world.mover,170,100);CtWorldTilemapBuild(&s->world.stream,ram,&s->world.cam);
  s->pass.resumeBlock=-1;s->pass.suspendNmis=3;s->pass.nmi[0]=4;
  s->battle.mem=ram;s->battle.glb=ram+0x10000;s->battle.frames=77;s->battle.actTgtN=1;s->battle.actTgtList[0]=3;s->battle.actTgtVal[0]=99;
  s->dma.nDma=1;s->dma.dma[0].vw=0x2200;s->dma.dma[0].n=2;s->dma.dma[0].pkt=2;s->dma.dma[0].off=4;s->dma.packet[2][4]=27;s->dma.packet[2][5]=49;
  s->queues.scriptN=2;s->queues.scriptDefer=1;s->queues.script[0][0]=0x18;s->queues.script[0][1]=4;s->queues.script[1][0]=0x19;s->queues.script[1][3]=1;
  s->queues.deathN=1;s->queues.death[0]=0xa1;s->queues.earlyScan=1;s->queues.earlyDeath[3]=1;s->queues.ctrStashed=1;
  s->queues.counter[0][2]=4;s->queues.counter[1][2]=1;s->queues.counter[2][2]=3;s->queues.counter[3][2]=2;
  return s;
}
int main(int argc,char** argv){
  for(int i=0;i<16;i++)raw[1+i*2]=32;
  const uint8_t* ext[2]={NULL,NULL};uint8_t id[32]={9},wrong[32]={8};
  if(argc==3&&!strcmp(argv[1],"--restore")){
    FILE* f=fopen(argv[2],"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long size=ftell(f);CHECK(size>0&&size<=CT_TE_STATE_MAX);rewind(f);
    uint8_t* p=malloc((size_t)size);CHECK(p);CHECK(fread(p,1,(size_t)size,f)==(size_t)size);CHECK(!fclose(f));
    CtTeStage* restored=CtTeStageRestore(detached(),p,(size_t)size,0,ext,id);CHECK(restored);uint8_t* q=NULL;size_t m=0;
    CHECK(CtTeStageCapture(restored,0,id,&q,&m));CHECK(m==(size_t)size&&!memcmp(q,p,m));
    CHECK(restored->battle.mem==CtSceneMem7E(restored->scene));CHECK(restored->queues.counter[2][2]==3);
    free(p);free(q);CtTeStageFree(restored);printf("DEV05.9 fresh-process component restore: %u checks passed\n",checks);return 0;
  }
  CtTeStage* a=sample();uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;
  CHECK(CtTeStageCapture(a,0,id,&p,&n));CHECK(n>0x20000);CtTeStage* b=CtTeStageRestore(detached(),p,n,0,ext,id);CHECK(b);
  uint8_t* ram=CtSceneMem7E(b->scene);CHECK(ram!=CtSceneMem7E(a->scene));CHECK(b->battle.mem==ram&&b->battle.glb==ram+0x10000);CHECK(!b->battle.frame&&!b->battle.ctx);
  CHECK(ram[0x2400]==88&&ram[0x101ec]==13);CHECK(b->battle.actTgtVal[0]==99&&b->queues.counter[2][2]==3);CHECK(b->dma.packet[2][5]==49);CHECK(b->player[0]==42.5&&b->player[1]==91.25);CHECK(b->pass.suspendNmis==3);
  CHECK(CtTeStageCapture(b,0,id,&q,&m));CHECK(n==m&&!memcmp(p,q,n));free(q);q=NULL;
  /* Re-exec the test program: no pointers or static state from the capturing
     process can be inherited. This checks components, not game boot. */
  char file[]="/tmp/trs-stage-XXXXXX";int fd=mkstemp(file);CHECK(fd>=0);FILE* f=fdopen(fd,"wb");CHECK(f);CHECK(fwrite(p,1,n,f)==n);CHECK(!fclose(f));
  pid_t child=fork();CHECK(child>=0);if(!child){execl(argv[0],argv[0],"--restore",file,(char*)NULL);_exit(127);}int status=0;CHECK(waitpid(child,&status,0)==child);unlink(file);CHECK(WIFEXITED(status)&&WEXITSTATUS(status)==0);
  /* Module globals are untouched until a later host explicitly installs. */
  CtTeBattleQueues initial={0},after;initial.scriptN=1;initial.script[0][1]=0x5f;CHECK(CtTeBattleQueuesInstall(&initial));
  CHECK(CtTeStageRestore(detached(),p,n,0,ext,wrong)==NULL);CHECK(CtTeStageRestore(detached(),p,n,1,ext,id)==NULL);
  for(unsigned i=0;i<CT_TE_STAGE_HEADER;i+=3)CHECK(CtTeStageRestore(detached(),p,i,0,ext,id)==NULL);
  for(unsigned i=1;i<=32;i++)CHECK(CtTeStageRestore(detached(),p,n-i,0,ext,id)==NULL);
  for(size_t i=0;i<n;i+=4093){p[i]^=1;CHECK(CtTeStageRestore(detached(),p,n,0,ext,id)==NULL);p[i]^=1;}
  /* Replace each part with an independently valid part from a different
     moment, reseal the whole packet. Cross-WRAM links must still reject it. */
  CtTeStage* alt=sample();CtSceneMem7E(alt->scene)[0x2400]^=1;CHECK(CtTeStageCapture(alt,0,id,&q,&m));CHECK(m==n);
  size_t off=CT_TE_STAGE_HEADER;for(unsigned i=0;i<CT_TE_STAGE_COUNT;i++){
    size_t z=CtTeStateU32(p+84+4*i);CHECK(z==CtTeStateU32(q+84+4*i));uint8_t* cp=malloc(n);CHECK(cp);memcpy(cp,p,n);memcpy(cp+off,q+off,z);reseal(cp,n);
    CHECK(CtTeStageRestore(detached(),cp,n,0,ext,id)==NULL);free(cp);off+=z;
  }
  free(q);q=NULL;CHECK(CtTeBattleQueuesGet(&after));CHECK(after.scriptN==1&&after.script[0][1]==0x5f);
  /* An explicitly installed isolated candidate reproduces the queue record. */
  CHECK(CtTeBattleQueuesInstall(&b->queues));CHECK(CtTeBattleQueuesGet(&after));CHECK(after.scriptN==2&&after.death[0]==0xa1&&after.counter[0][2]==4);CHECK(after.earlyDeath[3]==1);
  CtTeBattleQueues bad=after;bad.scriptN=9;CHECK(!CtTeBattleQueuesInstall(&bad));bad=after;bad.counter[1][2]=11;CHECK(!CtTeBattleQueuesInstall(&bad));bad=after;bad.script[1][3]=2;CHECK(!CtTeBattleQueuesInstall(&bad));CHECK(CtTeBattleQueuesGet(&after)&&after.scriptN==2);
  CHECK(CtTeBattleQueuesInstall(&initial));a->battle.mem=ram;CHECK(!CtTeStageCapture(a,0,id,&q,&m)&&!q&&!m);
  CHECK(CtSceneMem7E(a->scene)[0x2400]==88);CtTeStageFree(a);CtTeStageFree(b);CtTeStageFree(alt);free(p);
  printf("DEV05.9 coordinated staging: %u checks passed\n",checks);return 0;
}
