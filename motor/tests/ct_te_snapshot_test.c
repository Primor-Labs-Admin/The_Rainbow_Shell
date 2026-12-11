/* DEV05.7: synthetic component+envelope tests. No game assets, ROM or saves. */
#include "ct_vm.h"
#include "ct_te_snapshot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#x);exit(1);}}while(0)
typedef struct {unsigned calls,fail_at;uint8_t bytes[CT_TE_SNAPSHOT_COUNT];} Stage;
static int stage(void* ctx,const CtTeSnapshotPart* p){Stage* s=ctx;unsigned i=s->calls++;if(i==s->fail_at)return 0;s->bytes[i]=p->data[0];return 1;}
int main(void){
 uint8_t raw[34]={1};for(int i=0;i<16;i++)raw[1+i*2]=32;
 CtScene* a=CtSceneCreate(raw,sizeof raw,NULL,0);CtScene* b=CtSceneCreate(raw,sizeof raw,NULL,0);CHECK(a&&b);
 uint8_t *wa=CtSceneMem7E(a),*wb=CtSceneMem7E(b);CHECK(wa&&wb);wa[0x100]=42;wb[0x100]=42;
 wa[0x2400]=99;wa[0x1d00]=123;wa[0x27]=58;uint8_t* ga=CtSceneMem7E(a);ga[0x2401]=19;
 double pos[4]={45.25,91.5,1,2},out[4]={0};uint8_t* image=NULL;size_t n=0;
 CHECK(CtSceneCaptureComponent(a,pos,&image,&n));CHECK(n>131072);CHECK(CtSceneRestoreComponent(b,image,n,out));CHECK(!memcmp(pos,out,sizeof pos));CHECK(!memcmp(wa,wb,65536));
 uint8_t* image2=NULL;size_t n2=0;CHECK(CtSceneCaptureComponent(b,out,&image2,&n2));CHECK(n==n2&&!memcmp(image,image2,n));free(image2);
 /* Rejection leaves the candidate and caller's position unchanged. */
 wb[0x2400]=17;out[0]=888;for(size_t i=1;i<=96;i++){CHECK(!CtSceneRestoreComponent(b,image,n-i,out));CHECK(wb[0x2400]==17&&out[0]==888);}
 for(size_t i=0;i<n;i+=997){image[i]^=1;CHECK(!CtSceneRestoreComponent(b,image,n,out));CHECK(wb[0x2400]==17&&out[0]==888);image[i]^=1;}
 wb[0x100]=43;CHECK(!CtSceneRestoreComponent(b,image,n,out));CHECK(wb[0x2400]==17&&out[0]==888);wb[0x100]=42;
 uint8_t raw2[34];memcpy(raw2,raw,sizeof raw2);raw2[33]^=1;CtScene* other=CtSceneCreate(raw2,sizeof raw2,NULL,0);CHECK(other);CtSceneMem7E(other)[0x100]=42;CHECK(!CtSceneRestoreComponent(other,image,n,out));CtSceneFree(other);
 CtTeSnapshotPart p[CT_TE_SNAPSHOT_COUNT],parsed[CT_TE_SNAPSHOT_COUNT];uint32_t v[CT_TE_SNAPSHOT_COUNT];uint8_t vals[CT_TE_SNAPSHOT_COUNT];CtTeSnapshotStageFn f[CT_TE_SNAPSHOT_COUNT];
 for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){vals[i]=i+1;v[i]=i+1;p[i]=(CtTeSnapshotPart){v[i],&vals[i],1};f[i]=stage;}
 p[CTSS_SCENE-1]=(CtTeSnapshotPart){v[CTSS_SCENE-1],image,n};uint8_t* pack=NULL;size_t pn=0;CHECK(CtTeSnapshotPack(p,&pack,&pn));CHECK(CtTeSnapshotParse(pack,pn,v,parsed));
 for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++)CHECK(parsed[i].version==p[i].version&&parsed[i].len==p[i].len&&!memcmp(parsed[i].data,p[i].data,p[i].len));
 Stage s={0,999,{0}};CHECK(CtTeSnapshotStage(parsed,f,&s)&&s.calls==CT_TE_SNAPSHOT_COUNT);for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){s=(Stage){0,i,{0}};CHECK(!CtTeSnapshotStage(parsed,f,&s)&&s.calls==i+1);}
 for(unsigned i=0;i<CT_TE_SNAPSHOT_COUNT;i++){uint8_t* h=pack+16+i*12;for(unsigned off=0;off<12;off+=4){uint32_t old=CtTeStateU32(h+off);CtTeStatePut32(h+off,0);CHECK(!CtTeSnapshotParse(pack,pn,v,parsed));CtTeStatePut32(h+off,old);}uint32_t old=v[i];v[i]++;CHECK(!CtTeSnapshotParse(pack,pn,v,parsed));v[i]=old;}
 for(size_t i=0;i<CT_TE_SNAPSHOT_META;i++)CHECK(!CtTeSnapshotParse(pack,i,v,parsed));CHECK(!CtTeSnapshotParse(pack,pn-1,v,parsed));CHECK(!CtTeSnapshotParse(pack,pn+1,v,parsed));CHECK(CtTeSnapshotParse(pack,pn,v,parsed));
 char dir[]="/tmp/trs-snapshot-XXXXXX",base[512],path[4096];CHECK(mkdtemp(dir));snprintf(base,sizeof base,"%s/session",dir);uint8_t id[32]={1},wrong[32]={2};int lock=CtSramLock(base);CHECK(lock>=0);
 CHECK(CtTeStateStore(base,1,0,id,pack,pn));CHECK(!CtTeStateStore(base,1,0,id,pack,pn));CHECK(CtTeStateStore(base,0,0,id,pack,pn));CHECK(CtTeStatePath(base,1,0,path,sizeof path));uint8_t* disk=NULL;size_t dn=0;
 CHECK(CtTeStateRead(path,1,wrong,&disk,&dn)==-1&&!disk&&!dn);CHECK(CtTeStateRead(path,1,id,&disk,&dn)==1);CHECK(CtTeSnapshotParse(disk+CT_TE_STATE_HEADER,dn-CT_TE_STATE_HEADER,v,parsed));CHECK(CtSceneRestoreComponent(b,parsed[CTSS_SCENE-1].data,parsed[CTSS_SCENE-1].len,out));CHECK(wb[0x2400]==99&&!memcmp(out,pos,sizeof pos));free(disk);
 CHECK(CtTeStateStore(base,1,1,id,pack,pn));for(unsigned i=0;i<=1;i++)for(int bak=0;bak<=1;bak++){CHECK(CtTeStatePath(base,i,bak,path,sizeof path));unlink(path);}close(lock);snprintf(path,sizeof path,"%s.lock",base);unlink(path);CHECK(!rmdir(dir));free(pack);free(image);CtSceneFree(a);CtSceneFree(b);
 printf("PASS: %u component, directory, staged restore and disk envelope checks\n",checks);return 0;
}
