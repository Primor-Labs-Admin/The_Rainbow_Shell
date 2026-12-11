/* Synthetic state regression, no ROM, assets or player saves. Link with motor objects
   (field main renamed). Assertions are deliberately enabled even for Release objects. */
#include "ct_vm.h"
#include "sound/machine.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); exit(1); } } while(0)
static void write_file(const char* p,const void* b,size_t n){FILE* f=fopen(p,"wb");CHECK(f);CHECK(fwrite(b,1,n,f)==n);CHECK(!fclose(f));}
int main(void){
 char dir[]="/tmp/ct-state-components-XXXXXX",p[512];CHECK(mkdtemp(dir));snprintf(p,sizeof p,"%s/test.state",dir);
 uint8_t raw[34]={1};for(int i=0;i<16;i++)raw[1+i*2]=32;
 CtScene* sc=CtSceneCreate(raw,sizeof raw,NULL,0);CHECK(sc);
 uint8_t* w=CtSceneMem7E(sc);CHECK(w);w[0x100]=42;w[0x101]=0;w[0x2400]=99;
 double pos[4]={45.25,91.5,1,2},out[4]={0};CHECK(CtSceneSaveState(sc,p,pos));
 FILE* f=fopen(p,"rb");CHECK(f);CHECK(!fseek(f,0,SEEK_END));long len=ftell(f);CHECK(len>131072);rewind(f);uint8_t* b=malloc(len+65544);CHECK(b);CHECK(fread(b,1,len,f)==(size_t)len);fclose(f);
 CHECK(CtSceneStateLoc(p,NULL)==42);w[0x2400]=12;CHECK(CtSceneLoadState(sc,p,out)==2);CHECK(w[0x2400]==99&&!memcmp(out,pos,sizeof pos));
 w[0x2400]=77;out[0]=999;
 for(size_t i=1;i<=32;i++){write_file(p,b,len-i);CHECK(!CtSceneLoadState(sc,p,out));CHECK(CtSceneStateLoc(p,NULL)==-1);CHECK(w[0x2400]==77&&out[0]==999);}
 write_file(p,b,len);w[0x100]=43;CHECK(!CtSceneLoadState(sc,p,out));CHECK(w[0x2400]==77&&out[0]==999);w[0x100]=42;
 uint32_t sz;memcpy(&sz,b+8,4);double nan=NAN;memcpy(b+12+sz,&nan,8);write_file(p,b,len);CHECK(!CtSceneLoadState(sc,p,out));CHECK(w[0x2400]==77&&out[0]==999);memcpy(b+12+sz,pos,sizeof pos);
 const uint8_t tail[8]={'V','R','A','M',0,0,1,0};memcpy(b+len,tail,8);memset(b+len+8,0,65536);
 write_file(p,b,len+65543);CHECK(!CtSceneLoadState(sc,p,out));CHECK(CtSceneStateLoc(p,NULL)==-1);CHECK(w[0x2400]==77);
 write_file(p,b,len+65544);CHECK(CtSceneStateLoc(p,NULL)==42);CHECK(CtSceneLoadState(sc,p,out)==2);CHECK(w[0x2400]==99);
 free(b);CtSceneFree(sc);unlink(p);rmdir(dir);
 SndTiming* tim=calloc(1,sizeof *tim);CHECK(tim);SndMachine* m=SndMachineNew(tim);CHECK(m);SndMachinePortWrite(m,2,81);uint8_t* state=NULL;long n=0;CHECK(SndMachineSave(m,&state,&n));
 void* ptr=(void*)1;memcpy(&ptr,state+8+offsetof(SndRestore,mx)+offsetof(CtMixer,aram),sizeof ptr);CHECK(!ptr);
 SndMachinePortWrite(m,2,9);CHECK(SndMachineLoad(m,state,n));CHECK(m->in[2]==81);
 SndMachinePortWrite(m,2,19);for(int i=1;i<=24;i++){CHECK(!SndMachineLoad(m,state,n-i));CHECK(m->in[2]==19);}
 size_t off=12+sizeof(SndRestore)+offsetof(SndLogEntry,kind);uint8_t old=state[off];state[off]='Q';CHECK(!SndMachineLoad(m,state,n));CHECK(m->in[2]==19);state[off]=old;
 state[12+sizeof(SndRestore)+offsetof(SndLogEntry,k)]=4;CHECK(!SndMachineLoad(m,state,n));CHECK(m->in[2]==19);
 free(state);SndMachineFree(m);free(tim);printf("PASS: %u state-component checks (synthetic VM, WRAM, VRAM envelope and sound ports)\n",checks);return 0;
}
