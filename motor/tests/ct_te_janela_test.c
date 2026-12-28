// The window's shape as the host publishes it ("ui-janela", CtTeUiJanela): only the exact nine-byte record is taken.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../src/ct_abalone_embed.h"
#include "../src/ct_te_minimap.h"

static int checks, bad;
static void want(const char* name, int got, int expected) {
  checks++; if (got != expected) { bad++; printf("FAIL %s: %d, expected %d\n", name, got, expected); }
}
static void put(const char* path, const char* text) {
  unlink(path); FILE* f = fopen(path, "wb"); if (!f) exit(2); fputs(text, f); fclose(f);
}

int main(void) {
  char dir[] = "/tmp/trs-janela-XXXXXX", path[256], other[256];
  if (!mkdtemp(dir)) return 2;
  snprintf(path, sizeof path, "%s/ui-janela", dir); snprintf(other, sizeof other, "%s/other", dir);
  setenv("TRS_EMBEDDED", "1", 1); setenv("TRS_SESSION_DIR", dir, 1);
  want("absent", CtTeUiJanela(), 0);
  put(path, "TRSJ12388"); want("ultrawide", CtTeUiJanela(), 2388);
  put(path, "TRSJ11778"); want("16:9", CtTeUiJanela(), 1778);
  put(path, "TRSJ10999"); want("too narrow", CtTeUiJanela(), 0);
  put(path, "TRSJ16001"); want("too wide", CtTeUiJanela(), 0);
  put(path, "TRSJ1238"); want("short", CtTeUiJanela(), 0);
  put(path, "TRSJ123880"); want("long", CtTeUiJanela(), 0);
  put(path, "TRSJ22388"); want("other version", CtTeUiJanela(), 0);
  put(path, "TRSJ12x88"); want("not a number", CtTeUiJanela(), 0);
  put(other, "TRSJ12388"); unlink(path);
  if (symlink(other, path)) return 2;
  want("link", CtTeUiJanela(), 0);
  unlink(path); unlink(other); rmdir(dir);
  printf("ct_te_janela_test: %d checks, %d failures\n", checks, bad);
  return bad != 0;
}
