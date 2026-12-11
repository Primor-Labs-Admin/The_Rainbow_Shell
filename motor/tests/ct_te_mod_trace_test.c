#include "ct_mods.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint8_t* CtRomViewWritable(long* top){*top=0;return NULL;}
int CtRomViewHas(long off){(void)off;return 0;}
void CtRomViewMark(long off,long len){(void)off;(void)len;}
long CtRomViewMarkedReads(void){return 0;}
#define CK(x) do{if(!(x)){fprintf(stderr,"FAIL trace %d\n",__LINE__);return 1;}}while(0)
int main(int argc,char**argv){
  CK(argc==4);FILE*f=fopen(argv[1],"rb");CK(f);CK(!fseek(f,0,SEEK_END));long n=ftell(f);CK(n>=29&&n<=30);rewind(f);uint8_t*d=malloc((size_t)n);CK(d);CK(fread(d,1,(size_t)n,f)==(size_t)n);fclose(f);long original=n;uint8_t h[32],j[32],zero[32]={0};
  CK(!CtModsTraceDigest(h)&&!memcmp(h,zero,32));int r=CtModsOverlay(&d,&n,argv[1]);CK(r==atoi(argv[2]));CK(!CtModsTraceDigest(h));CK(n==original&&d[28]==atoi(argv[3]));CtModsApply();
  int enabled=getenv("CT_TE_STATE_PROBE_FRAME")!=NULL;if(!enabled||r<0){CK(!CtModsTraceDigest(h)&&!memcmp(h,zero,32));puts("refused");}else{CK(CtModsTraceDigest(h)&&memcmp(h,zero,32));CK(CtModsTraceDigest(j)&&!memcmp(h,j,32));for(int i=0;i<32;i++)printf("%02x",h[i]);puts("");}
  free(d);return 0;
}
