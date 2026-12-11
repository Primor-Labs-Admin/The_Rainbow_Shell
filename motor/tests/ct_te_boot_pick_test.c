#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "ct_te_boot_pick.h"
#include "ct_te_save_preview.h"
#include "menu.h"
#define CHECK(v) do { if(!(v)){fprintf(stderr,"FAIL line %d\n",__LINE__);return 1;} checks++; }while(0)
static unsigned checks;
static void put16(uint8_t* p,unsigned n){p[0]=n;p[1]=n>>8;}
static unsigned sumslot(uint8_t* p){unsigned sum=0,carry=0;for(int y=0x9fe;y>=0;y-=2){unsigned v=sum+p[y]+(p[y+1]<<8)+carry;carry=v>65535;sum=v&65535;}return sum;}
static void hexhash(const uint8_t* data,size_t n,char out[65]){uint8_t h[32];CtTeSha256(data,n,h);for(int i=0;i<32;i++)sprintf(out+2*i,"%02x",h[i]);}
int main(void){
  CHECK(CtTeBootPickParse("new")==-1);CHECK(CtTeBootPickParse(NULL)==-2);
  const char* bad[]={"","0","10","-1","new ","../1"," 1","1x","01","NEW"};
  for(unsigned i=0;i<sizeof bad/sizeof *bad;i++)CHECK(CtTeBootPickParse(bad[i])==-2);
  char dir[]="/tmp/trs-boot-test-XXXXXX";CHECK(mkdtemp(dir)!=NULL);
  uint8_t page[8192]={0},wram[0x20000]={0};
  static uint8_t rgb[CT_TE_PREVIEW_RGB],stored[CT_TE_PREVIEW_HEAD+CT_TE_PREVIEW_RGB];
  memset(rgb,55,sizeof rgb);
  for(int pg=0;pg<3;pg++){
    char battery[4096];snprintf(battery,sizeof battery,"%s/page%d",dir,pg);
    memset(page,0,sizeof page);
    for(int sl=0;sl<3;sl++){
      int id=pg*3+sl; uint8_t* b=page+sl*0xa00;
      b[0x5f3]=(uint8_t)(id+2);b[0x5f5]=(uint8_t)(id+10);b[0x603]=(uint8_t)(id+1);
      put16(page+0x1ff8+sl*2,0xe41b);put16(page+0x1ff0+sl*2,sumslot(b));
    }
    for(int sl=0;sl<3;sl++){
      int id=pg*3+sl; char pick[2]={(char)('1'+id),0};char hash[65];
      CHECK(CtTeBootPickParse(pick)==id);CHECK(CtMenuSaveSlotValid(page,sizeof page,sl));
      hexhash(page+sl*0xa00,0xa00,hash);CHECK(CtTeBootPickMatches(page,sizeof page,sl,hash));
      CHECK(!CtTeBootPickMatches(page,sizeof page,(sl+1)%3,hash));
      memset(wram,0,sizeof wram);CHECK(CtMenuSaveLoad(page,sizeof page,sl,wram)>0);
      CHECK(wram[0x100]==id+2 && wram[0x102]==id+10 && wram[0x10000]==id+1);
      CHECK(CtTeSavePreview(battery,sl,page,sizeof page,rgb,256,224));
      char path[4096];CHECK(CtTeSavePreviewPath(battery,sl,path,sizeof path));
      CHECK(CtSramRead(path,stored,sizeof stored)==1);CHECK(!memcmp(stored,"TRSPREV1",8));
      uint8_t h[32];CtTeSha256(page+sl*0xa00,0xa00,h);CHECK(!memcmp(stored+8,h,32));
      CtTeSha256(rgb,sizeof rgb,h);CHECK(!memcmp(stored+40,h,32));CHECK(!memcmp(stored+72,rgb,sizeof rgb));
      page[sl*0xa00+0x5f3]^=1;CHECK(!CtTeBootPickMatches(page,sizeof page,sl,hash));CHECK(!CtMenuSaveSlotValid(page,sizeof page,sl));page[sl*0xa00+0x5f3]^=1;
      CHECK(unlink(path)==0);CHECK(symlink("nonexistent",path)==0);CHECK(!CtTeSavePreview(battery,sl,page,sizeof page,rgb,256,224));CHECK(unlink(path)==0);
    }
  }
  CHECK(rmdir(dir)==0);printf("DEV054 native codec / request / preview: %u checks passed\n",checks);return 0;
}
