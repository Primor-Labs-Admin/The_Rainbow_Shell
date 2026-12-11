#include "ct_crono_catalog.h"
#include <assert.h>
#include <stdio.h>
#define H "TRSCRONO/1\n"
#define HASH "1234567890abcdef1234567890abcdef1234567890abcdef1234567890abcdef"
#define K "1234567890abcdef\t100\t3\t2\t10\t187\t100\t4\t2\t" HASH "\tC001\t"
#define ROW K "Texto sintético: ação.\n"
int main(void){
  CtCronoCatalog cat={0};
  assert(CtCronoCatalogRead(&cat,H,sizeof H-1)&&cat.count==0);
  assert(CtCronoCatalogRead(&cat,H ROW,sizeof(H ROW)-1)&&cat.count==1);
  CtTe27Key k=cat.lines[0].key;
  assert(!strcmp(CtCronoFind(&cat,&k,1,1,1,1,0),"Texto sintético: ação."));
  assert(!CtCronoFind(&cat,&k,0,1,1,1,0));
  assert(!CtCronoFind(&cat,&k,1,0,1,1,0));
  assert(!CtCronoFind(&cat,&k,1,1,0,1,0));
  assert(!CtCronoFind(&cat,&k,1,1,1,0,0));
  assert(!CtCronoFind(&cat,&k,1,1,1,1,1));
  k.pc++;assert(!CtCronoFind(&cat,&k,1,1,1,1,0));
  const char *bad[]={"TRSCRONO/2\n",H K "\n",H K " \n",H K "x\f\n",H K "\xc3\n",H ROW ROW,H K "sem quebra",H "1234567890abcdef\t100\t512\t2\t10\t187\t100\t4\t2\t" HASH "\tC001\tX\n",H "1234567890abcdef\t100\t3\t2\t100\t187\t100\t4\t2\t" HASH "\tC001\tX\n"};
  for(size_t i=0;i<sizeof bad/sizeof *bad;i++){
    assert(!CtCronoCatalogRead(&cat,bad[i],strlen(bad[i])));assert(cat.count==1);assert(!strcmp(cat.lines[0].text,"Texto sintético: ação."));
  }
  assert(CtCronoCatalogRead(&cat,H,sizeof H-1)&&cat.count==0);
  puts("CRONO CATALOG: 19 scenarios PASS (synthetic, no runtime)");return 0;
}
