/* Same-build test of the real VM/staging code. Synthetic bytecode only. */
#include "ct_te_stage.h"
#include "ct_transfer_origin.h"
#include "ct_te_state_store.h"
#include <stdio.h>
static unsigned checks, reports;
#define CHECK(x) do { ++checks; if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static void observe(const CtTransferEvent* e){(void)e;reports++;}
int main(void){
  uint8_t raw[34]={1},id[32]={9};const uint8_t* ext[2]={0};for(int i=0;i<16;i++)raw[1+i*2]=32;
  CtTeStage* live=calloc(1,sizeof *live);CHECK(live);live->scene=CtSceneCreate(raw,sizeof raw,NULL,0);CHECK(live->scene);
  uint8_t* ram=CtSceneMem7E(live->scene);ram[0x100]=0xfe;ram[0x101]=1;ram[0x2000]=0x99;live->player[0]=77.5;
  live->battle.mem=ram;live->battle.glb=ram+0x10000;live->pass.resumeBlock=-1;
  CtWorldEnter(&live->world.cam,&live->world.mover,170,100);CtWorldTilemapBuild(&live->world.stream,ram,&live->world.cam);
  uint8_t *p=NULL,*q=NULL;size_t n=0,m=0;CHECK(CtTeStageCapture(live,0,id,&p,&n));
  uint8_t hash[32],after[32];CtTeSha256(ram,0x20000,hash);
  g_ctTransferObserver=observe;
  CtScene* blank=CtSceneCreateDetached(raw,sizeof raw,0x1fe);CHECK(blank);CHECK(CtSceneMem7E(blank)[0x100]==0xfe);CHECK(CtSceneMem7E(blank)[0x101]==1);CHECK(CtSceneMem7E(blank)[0x2980]==0);CHECK(CtSceneMem7E(blank)[0x2000]==0);CtSceneFree(blank);CHECK(!reports);
  CHECK(!CtSceneCreateDetached(NULL,34,0));CHECK(!CtSceneCreateDetached(raw,0,0));CHECK(!CtSceneCreateDetached(raw,33-1,0));CHECK(!CtSceneCreateDetached(raw,34,512));CHECK(!CtSceneCreateDetached(raw,0xe001,0));
  uint8_t tooMany[]={65};CHECK(!CtSceneCreateDetached(tooMany,1,0));
  for(unsigned i=0;i<32;i++)CHECK(!CtTeStageRestoreFromScript(raw,sizeof raw,0x1fe,p,n-i-1,0,ext,id));
  CHECK(!CtTeStageRestoreFromScript(raw,sizeof raw,0x1ff,p,n,0,ext,id));
  raw[33]=1;CHECK(!CtTeStageRestoreFromScript(raw,sizeof raw,0x1fe,p,n,0,ext,id));raw[33]=0;
  CtTeStage* r=CtTeStageRestoreFromScript(raw,sizeof raw,0x1fe,p,n,0,ext,id);CHECK(r);CHECK(r->scene!=live->scene);CHECK(r->battle.mem==CtSceneMem7E(r->scene));CHECK(r->battle.mem!=ram);
  CHECK(CtTeStageCapture(r,0,id,&q,&m));CHECK(m==n&&!memcmp(p,q,n));CtTeStageFree(r);free(q);
  CHECK(!reports);CtTeSha256(ram,0x20000,after);CHECK(!memcmp(hash,after,32));
  g_ctTransferObserver=NULL;CtTeStageFree(live);free(p);printf("DEV05.10 isolated VM: %u checks passed\n",checks);return 0;
}
