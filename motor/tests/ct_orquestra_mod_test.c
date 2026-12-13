/* The Rainbow Shell (orquestra): loading the orchestra from an installed mod (CtOrquestraLoadMod, CT_ORQ_MOD="id=opt",
   root CT_MODS_DIR). Synthetic data only: three made-up instruments with made-up 18-byte heads stand in for the game's
   (the audio functions orquestra.c calls are stubbed here), WAVs are generated sine waves.
   Accepted: a valid selection whose <root>/<id>/orquestra holds a valid TRSORQ/1 map. Refused (NULL, the original sound):
   no selection, two selections, a bad id, a relative root, a missing mod, a link instead of the mod folder, a mod
   without the orquestra folder, a map that cites a missing file or a file outside the folder, an unknown instrument.
     cc -std=gnu11 -Wall -Wextra -Werror -O2 -Imotor/src -Imotor/src/sound motor/tests/ct_orquestra_mod_test.c \
        motor/src/sound/orquestra.c motor/src/sound/external_pcm.c -lm -o /tmp/ct_orquestra_mod_test
     /tmp/ct_orquestra_mod_test /tmp/alguma-pasta-vazia */
#include "../src/sound/orquestra.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static uint8_t heads[3][18];
int CtAudioInstrumentCount(const CtAudio* a) { (void)a; return 3; }
const uint8_t* CtAudioSampleBlock(const CtAudio* a, int instr, int* lenOut) {
  (void)a; if (instr < 1 || instr > 3) return NULL; *lenOut = 18; return heads[instr - 1]; }
int CtAudioExternalBegin(CtAudio* a, const uint8_t* m, CtAudioExternalEvent cb, void* ctx) { (void)a; (void)m; (void)cb; (void)ctx; return 0; }
int CtAudioExternalActive(const CtAudio* a) { (void)a; return 0; }
int CtAudioExternalVoz(CtAudio* a, CtAudioExternalVozFn fn, void* ctx) { (void)a; (void)fn; (void)ctx; return 0; }

static char T[512];
static void put(const char* rel, const void* d, size_t n) {
  char p[1024]; snprintf(p, sizeof p, "%s/%s", T, rel);
  FILE* f = fopen(p, "wb"); assert(f); assert(fwrite(d, 1, n, f) == n); fclose(f);
}
static void puts_(const char* rel, const char* s) { put(rel, s, strlen(s)); }
static void dir(const char* rel) { char p[1024]; snprintf(p, sizeof p, "%s/%s", T, rel); assert(!mkdir(p, 0755)); }
static void wav(const char* rel) {
  enum { N = 2000 }; uint8_t b[44 + N * 2]; uint32_t v;
  memcpy(b, "RIFF", 4); v = 36 + N * 2; memcpy(b + 4, &v, 4); memcpy(b + 8, "WAVEfmt ", 8);
  v = 16; memcpy(b + 16, &v, 4); uint16_t h[] = {1, 1}; memcpy(b + 20, h, 4); v = 32040; memcpy(b + 24, &v, 4);
  v = 64080; memcpy(b + 28, &v, 4); uint16_t h2[] = {2, 16}; memcpy(b + 32, h2, 4); memcpy(b + 36, "data", 4);
  v = N * 2; memcpy(b + 40, &v, 4);
  for (int i = 0; i < N; i++) { int16_t s = (int16_t)(8000 * sin(i * 0.1)); memcpy(b + 44 + 2 * i, &s, 2); }
  put(rel, b, sizeof b);
}
static const CtAudio* A(void) { static int dummy; return (const CtAudio*)&dummy; }
static int loads(const char* root, const char* sel) {
  CtOrquestra* o = CtOrquestraLoadMod(root, sel, A());
  int n = CtOrquestraInstrumentos(o); CtOrquestraFree(o); return n;
}

int main(int argc, char** argv) {
  assert(argc == 2 && strlen(argv[1]) < 400);
  snprintf(T, sizeof T, "%s", argv[1]);
  for (int i = 0; i < 3; i++) for (int k = 0; k < 18; k++) heads[i][k] = (uint8_t)(0x40 * (i + 1) + k * 7);
  dir("mods"); dir("mods/orquestra"); dir("mods/orquestra/orquestra"); dir("mods/vazio"); dir("fora");
  puts_("mods/orquestra/mod.json", "{}");
  wav("mods/orquestra/orquestra/a.wav"); wav("mods/orquestra/orquestra/b.wav"); wav("fora/x.wav");
  const char* bom = "TRSORQ/1\nI 01 33288 150\nS 01 a.wav 490591 100 1900 110\nS 01 b.wav 389515 0 0 90\nI 03 46101 190\nS 03 b.wav 46100 0 0 120\n";
  puts_("mods/orquestra/orquestra/orquestra.txt", bom);
  char root[600]; snprintf(root, sizeof root, "%s/mods", T);
  char rel[] = "mods";
  int casos = 0;
  /* accepted */
  assert(loads(root, "orquestra=on") == 2); casos++;                     // two instruments swapped
  /* refused: the selection */
  assert(!CtOrquestraLoadMod(root, "", A())); casos++;
  assert(!CtOrquestraLoadMod(root, NULL, A())); casos++;
  assert(!CtOrquestraLoadMod(root, "orquestra=on,golpes_novos=on", A())); casos++;
  assert(!CtOrquestraLoadMod(root, "../orquestra=on", A())); casos++;
  assert(!CtOrquestraLoadMod(root, "Orquestra=on", A())); casos++;
  assert(!CtOrquestraLoadMod(rel, "orquestra=on", A())); casos++;          // relative root
  assert(!CtOrquestraLoadMod(NULL, "orquestra=on", A())); casos++;
  /* refused: the folders */
  assert(!CtOrquestraLoadMod(root, "falta=on", A())); casos++;            // mod not installed
  assert(!CtOrquestraLoadMod(root, "vazio=on", A())); casos++;            // mod without the orquestra folder
  char alvo[700], link[700]; snprintf(alvo, sizeof alvo, "%s/mods/orquestra", T); snprintf(link, sizeof link, "%s/mods/ligacao", T);
  assert(!symlink(alvo, link));
  assert(!CtOrquestraLoadMod(root, "ligacao=on", A())); casos++;          // a link instead of the mod folder
  /* refused: the map */
  puts_("mods/orquestra/orquestra/orquestra.txt", "TRSORQ/1\nI 01 33288 150\nS 01 falta.wav 490591 0 0 110\n");
  assert(!CtOrquestraLoadMod(root, "orquestra=on", A())); casos++;        // a missing recording
  puts_("mods/orquestra/orquestra/orquestra.txt", "TRSORQ/1\nI 01 33288 150\nS 01 ../../../fora/x.wav 490591 0 0 110\n");
  assert(!CtOrquestraLoadMod(root, "orquestra=on", A())); casos++;        // a file outside the folder
  puts_("mods/orquestra/orquestra/orquestra.txt", "TRSORQ/1\nI 09 33288 150\nS 09 a.wav 490591 0 0 110\n");
  assert(!CtOrquestraLoadMod(root, "orquestra=on", A())); casos++;        // an instrument the game does not have
  puts_("mods/orquestra/orquestra/orquestra.txt", "TRSORQ/1\nI 01 33288 150\n");
  assert(!CtOrquestraLoadMod(root, "orquestra=on", A())); casos++;        // an instrument without a recording
  /* control: the good map again */
  puts_("mods/orquestra/orquestra/orquestra.txt", bom);
  assert(loads(root, "orquestra=on") == 2); casos++;
  printf("ct_orquestra_mod_test: %d casos, todos certos\n", casos);
  return 0;
}
