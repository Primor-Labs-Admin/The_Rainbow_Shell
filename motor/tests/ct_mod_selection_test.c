#include "../src/ct_mod_selection.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
  const char* good[] = {NULL, "", "a=on", "a=on,b=pt-BR", "a1_=OFF"};
  const char* bad[] = {"../a=on", "a=../../x", "a=on,a=off", "a=on,a=on", "a=on,", ",a=on", "a=", "=on", "A=on", "a=on b=off", "a=on+b=on", "a=on,,b=off", "a=on/b", "a=on\\b"};
  for(size_t i=0;i<sizeof(good)/sizeof(*good);++i) assert(CtModSelectionValid(good[i]));
  for(size_t i=0;i<sizeof(bad)/sizeof(*bad);++i) assert(!CtModSelectionValid(bad[i]));
  char longopt[90]; memset(longopt,'x',sizeof longopt); longopt[0]='a';longopt[1]='=';longopt[89]=0;assert(!CtModSelectionValid(longopt));
  puts("20 controles de selecao: OK");
  return 0;
}
