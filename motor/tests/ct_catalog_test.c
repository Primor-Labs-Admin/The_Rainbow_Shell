#include "../src/idioma.h"
#include "../src/settings.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static CtSettings settings;
CtSettings* CtSettingsGet(void) { return &settings; }
int main(int argc,char** argv) {
  assert(argc == 2);
  settings.idioma = CT_IDIOMA_PT;
  int expected = atoi(argv[1]);
  assert(CtIdiomaDisponivel() == (expected > 0));
  int n=0; const char *a,*b;
  while (CtIdiomaPar(n,&a,&b)) { assert(a && b && *a && *b); ++n; }
  assert(n == expected);
  if (!expected || (getenv("CT_IDIOMA") && !strcmp(getenv("CT_IDIOMA"),"en"))) {
    assert(CtIdioma() == CT_IDIOMA_EN);
    assert(!strcmp(CtTr("In use: %s"),"In use: %s"));
  } else {
    assert(CtIdioma() == CT_IDIOMA_PT);
    assert(!strcmp(CtTr("In use: %s"),"Em uso: %s"));
    assert(!strcmp(CtTr("unknown key"),"unknown key"));
    if (expected == 111) {
      assert(!strcmp(CtTr("Options  (Back closes)"),"Opções  (Voltar fecha)"));
      CtIdiomaSemAcento(1);
      assert(!strcmp(CtTr("Options  (Back closes)"),"Opcoes  (Voltar fecha)"));
    }
  }
  printf("catalog: %d entries OK\n",n);
  return 0;
}
