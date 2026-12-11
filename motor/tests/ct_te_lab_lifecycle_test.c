/* Actual VM/SPC partial checkpoint fixture. No player files. */
#define main previous_fixture_main
#include "ct_te_fresh_field_test.c"
#undef main
#include "ct_te_lab_rewind.h"
static void writeBytes(const char* p,const void* b,size_t n){FILE* f=fopen(p,"wb");CK(f);CK(fwrite(b,1,n,f)==n);CK(!fclose(f));}
static void verifyBytes(const char* p,const void* b,size_t n){FILE* f=fopen(p,"rb");CK(f);uint8_t* tmp=malloc(n);CK(tmp);CK(fread(tmp,1,n,f)==n&&fgetc(f)==EOF&&!memcmp(tmp,b,n));CK(!fclose(f));free(tmp);}
static int adopt(Private* active,CtTeFieldJoint* candidate,const SndTiming* t,const uint8_t* expect,size_t n){
  Private p={candidate,newAudio(t)};uint8_t* b=NULL;size_t z=0;
  int ok=CtAudioInstallComponent(p.a,p.f->audio,CtSceneMem7E(p.f->scene))&&capture(&p,&b,&z)&&z==n&&!memcmp(b,expect,n);free(b);
  if(!ok){drop(&p);return 0;}Private old=*active;*active=p;drop(&old);return 1;
}
int main(int argc,char** argv){CK(argc==2);raw[0]=1;for(int i=0;i<16;i++)raw[1+i*2]=32;CtTeSha256((const uint8_t*)"DEV05.24 lab",12,id);
  SndTiming* t=calloc(1,sizeof *t);uint8_t* ipl=calloc(1,0x10000);CK(t&&ipl);memcpy(ipl+0xffc0,apu_bootRom(),64);CK(SndTimingBuild(t,ipl,0xffc0,0));free(ipl);
  Private p=initial(t);CtTeLabContext c={.script=raw,.script_len=sizeof raw,.audio=p.a,.location=42};memcpy(c.identity,id,32);
  uint8_t* b[9]={0};size_t z[9]={0};int16_t pcm[1600],expectedPCM[9][1600];
  for(unsigned i=0;i<9;i++){CK(capture(&p,&b[i],&z[i]));if(i<8){advance(&p,pcm);memcpy(expectedPCM[i+1],pcm,sizeof pcm);}}
  CK(!CtTeFieldJointGameplayAllowed());CtTeFieldJoint* candidate=CtTeLabStage(&c,b[3],z[3]);CK(candidate&&candidate->clock.frame==3);CtTeFieldJointFree(candidate);candidate=NULL;
  CK(!CtTeLabStage(&c,b[3],z[3]-1));b[3][64]^=1;CK(!CtTeLabStage(&c,b[3],z[3]));b[3][64]^=1;
  char base[4096],primary[4096],bak[4096],quick[4096],sram[4096],tmp[4096];CK(CtTeLabBase(argv[1],base));CK(CtTeStatePath(base,0,0,primary,sizeof primary));CK(CtTeStatePath(base,0,1,bak,sizeof bak));CK(CtTeStatePath(base,1,0,quick,sizeof quick));
  CK(snprintf(sram,sizeof sram,"%s/ct_sram.srm",argv[1])>0);static uint8_t sentinel[8192]={42};writeBytes(sram,sentinel,sizeof sentinel);
  CK(CtTeLabRecover(argv[1],0,&c,&candidate)==0&&!candidate);CK(CtTeLabRecover(argv[1],1,&c,&candidate)==0&&!candidate);
  CtTeLabAuto a={.interval=3};CK(CtTeLabAutoTick(&a,argv[1],&c,b[0],z[0])==1&&a.last==0);CK(CtTeLabAutoTick(&a,argv[1],&c,b[1],z[1])==0);CK(CtTeLabAutoTick(&a,argv[1],&c,b[2],z[2])==0);CK(CtTeLabAutoTick(&a,argv[1],&c,b[3],z[3])==1&&a.last==3);CK(CtTeLabAutoTick(&a,argv[1],&c,b[2],z[2])==-1);
  CK(CtTeLabStore(argv[1],1,&c,b[5],z[5]));CK(CtTeLabRecover(argv[1],1,&c,&candidate)==1&&candidate->clock.frame==5);CtTeFieldJointFree(candidate);candidate=NULL;
  CK(CtTeLabRecover(argv[1],0,&c,&candidate)==1&&candidate->clock.frame==3);CtTeFieldJointFree(candidate);candidate=NULL;
  CtTeLabContext wrong=c;wrong.identity[0]^=1;CK(CtTeLabRecover(argv[1],0,&wrong,&candidate)==-1&&!candidate);CK(!CtTeLabStore(argv[1],1,&wrong,b[6],z[6]));
  int lock=CtSramLock(base);CK(lock>=0);CK(CtTeLabRecover(argv[1],0,&c,&candidate)==-1&&!candidate);CK(!CtTeLabStore(argv[1],1,&c,b[6],z[6]));close(lock);
  CK(!chmod(argv[1],0755));CK(!CtTeLabStore(argv[1],1,&c,b[6],z[6]));CK(!chmod(argv[1],0700));
  /* Damage primary only; valid backup is selected without editing either. */
  uint8_t damaged[]={0x71,0x22,0x33};writeBytes(primary,damaged,sizeof damaged);
  CK(CtTeLabRecover(argv[1],0,&c,&candidate)==2&&candidate->clock.frame==0);CtTeFieldJointFree(candidate);candidate=NULL;verifyBytes(primary,damaged,sizeof damaged);
  CK(CtTeLabAutoTick(&a,argv[1],&c,b[6],z[6])==-1&&a.last==3);
  /* A structurally valid disk envelope with invalid inner bytes is refused. */
  CK(unlink(primary)==0);CK(unlink(bak)==0);CK(CtTeStateStore(base,0,1,id,damaged,sizeof damaged));CK(CtTeLabRecover(argv[1],0,&c,&candidate)==-1&&!candidate);CK(!CtTeLabStore(argv[1],0,&c,b[6],z[6]));CK(unlink(primary)==0);
  CK(symlink(sram,primary)==0);CK(CtTeLabRecover(argv[1],0,&c,&candidate)==-1&&!candidate);CK(!CtTeLabStore(argv[1],0,&c,b[6],z[6]));CK(unlink(primary)==0);
  CK(CtTeLabRecover(argv[1],1,&c,&candidate)==1&&candidate->clock.frame==5);CtTeFieldJointFree(candidate);candidate=NULL;
  verifyBytes(sram,sentinel,sizeof sentinel);
  /* Bounded history, generation tickets, private atomic adoption, replay. */
  CtTeLabHistory h={0};CK(!CtTeLabHistoryInit(&h,&c,0,4));CK(!CtTeLabHistoryInit(&h,&c,CT_TE_STATE_MAX+1u,4));CK(CtTeLabHistoryInit(&h,&c,z[0]*4,4));
  CK(!CtTeLabHistoryInit(&h,&c,z[0]*4,4));
  for(unsigned i=0;i<=5;i++){CK(CtTeLabHistoryPush(&h,&c,b[i],z[i]));CK(h.used<=h.budget&&h.count<=4);}
  CK(h.count>=2&&h.entry[0].frame>0&&h.entry[h.count-1].frame==5);CK(!CtTeLabHistoryPush(&h,&c,b[5],z[5]));CK(!CtTeLabHistoryPush(&h,&wrong,b[6],z[6]));
  CtTeLabTicket ticket={0};candidate=CtTeLabHistoryPrepare(&h,&c,4,8,&ticket);CK(candidate&&candidate->clock.frame==4);CtTeFieldJointFree(candidate);candidate=NULL;
  CK(CtTeLabHistoryPush(&h,&c,b[6],z[6]));CK(!CtTeLabHistoryBranch(&h,&ticket));CK(!CtTeLabHistoryPrepare(&h,&c,0,8,&ticket));CK(!CtTeLabHistoryPrepare(&h,&c,6,0,&ticket));
  candidate=CtTeLabHistoryPrepare(&h,&c,5,8,&ticket);CK(candidate&&candidate->clock.frame==5);unsigned count=h.count;size_t bytes=h.used;
  CK(h.count==count&&h.used==bytes);uint8_t* guard=NULL;size_t gn=0;CK(capture(&p,&guard,&gn)&&gn==z[8]&&!memcmp(guard,b[8],gn));free(guard);
  CK(adopt(&p,candidate,t,b[5],z[5]));candidate=NULL;c.audio=p.a;CK(CtTeLabHistoryBranch(&h,&ticket));CK(h.count<count&&h.entry[h.count-1].frame==5&&h.used<bytes);CK(!CtTeLabHistoryBranch(&h,&ticket));
  for(unsigned i=6;i<=8;i++){advance(&p,pcm);CK(!memcmp(pcm,expectedPCM[i],sizeof pcm));uint8_t* fresh=NULL;size_t fn=0;CK(capture(&p,&fresh,&fn)&&fn==z[i]&&!memcmp(fresh,b[i],fn));CK(CtTeLabHistoryPush(&h,&c,fresh,fn));free(fresh);}
  CtTeLabHistoryFree(&h);CK(!h.count&&!h.used);CK(CtTeLabHistoryInit(&h,&c,z[0]-1,1));CK(!CtTeLabHistoryPush(&h,&c,b[0],z[0]));CtTeLabHistoryFree(&h);
  for(unsigned i=0;i<9;i++)free(b[i]);drop(&p);free(t);verifyBytes(sram,sentinel,sizeof sentinel);CK(unlink(sram)==0);CK(unlink(quick)==0);CK(snprintf(tmp,sizeof tmp,"%s.lock",base)>0);CK(unlink(tmp)==0);
  printf("DEV05.21-24 lab lifecycle: %u checks passed\n",checks);return 0;
}
