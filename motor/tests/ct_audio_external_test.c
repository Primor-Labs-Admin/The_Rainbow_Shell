#include "../src/voz.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char** argv) {
  assert(argc==3);
  int expect=atoi(argv[1]), decode=atoi(argv[2]);
  CtVozInit(48000); CtVozOpcao(1);
  assert(CtVozLigado()==expect);
  int16_t b[1600]={0};
  CtVozAcao(0,0,0,0);
  CtVozMix(b,800);
  for(int i=0;i<1600;++i) assert(b[i]==0); // delay of one frame
  memset(b,0,sizeof b); CtVozMix(b,800);
  int nonzero=0; for(int i=0;i<1600;++i) nonzero+=b[i]!=0;
  assert((nonzero>0)==(expect && decode));
  if(expect && decode) {
    CtVozOpcao(0);
    // Explicit env controls the option in product; test the disabled process separately.
  }
  int rc=CtVozConfere();
  assert((rc==0)==decode);
  printf("audio enabled=%d decoded=%d mixed=%d OK\n",expect,decode,nonzero);
  return 0;
}
