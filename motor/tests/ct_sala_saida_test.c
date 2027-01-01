// Uma sala 3D de mentira (docs/SALAS_SUMICOS_E_SAIDAS.md): a seta de `saida`, e a figura em cima e dentro de um móvel.
//   cc -std=gnu11 -DCT_ARTE_COMPACTA -I motor/src -I motor/webp $(sdl2-config --cflags) motor/tests/ct_sala_saida_test.c (segue)
//      motor/src/{cenario_hd,cenario_25d,cenario_gpu,mapa_25d,sprite_png,sprite_hd,viagem_3d,vis25d}.c motor/webp/src/*/*.c $(sdl2-config --libs) -lm -ldl -o t && ./t PASTA
#include "cenario_25d.h"
#include "assets.h"
#include "scene.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const uint8_t* CtAssetGet(const CtAssets* a, uint32_t t, uint32_t i, uint32_t* n) { (void)a; (void)t; (void)i; (void)n; return NULL; }
int CtAssetsValidate(const uint8_t* d, long n) { (void)d; (void)n; return 0; }
int CtComposeSpriteBox(const uint8_t* b, uint32_t n, int f, uint8_t* o, uint8_t* p, int* x) { (void)b; (void)n; (void)f; (void)o; (void)p; (void)x; return 0; }
static const uint8_t W[] = {82,73,70,70,76,0,0,0,87,69,66,80,86,80,56,76,63,0,0,0,47,2,64,0,16,47,160,160,109,27,166,237,30,127,188,151,134,154,182,13,152,126,45,127,186,83,97,219,54,72,97,240,255,191,68,32,105,99,244,61,249,3,248,63,136,135,246,40,246,82,17,8,4,40,99,197,3,159,68,244,63,198,11,0};   // 3 x 2, sem perdas, com transparência
enum { LARG = 256, K = 2 };
static uint8_t out[LARG * K * CT_MOT_H * K * 3]; static CtMotFrame m; static int sx[256], sy[256];
// A sala (chão 0..200 x 0..160; balcão de 16 de altura, d 80..110) com `extra`: quantos pontos da figura (pés em 100,y) e da seta aparecem.
static int mede(const char* dir, const char* nome, const char* extra, int y, long* fig, long* seta) {
  char p[600]; snprintf(p, sizeof p, "%s/%s.txt", dir, nome); FILE* f = fopen(p, "w"); if (!f) return 0;
  fprintf(f, "atlas a.png\n%s"
    "quadro 0 0 0 0 0 200 0 0 0 0 200 160 0 0 0 0 160 0 0 0 1\n"
    "quadro 0 80 16 0 0 200 80 16 0 0 200 110 16 0 0 0 110 16 0 0 1\n"
    "quadro 0 110 16 0 0 200 110 16 0 0 200 110 0 0 0 0 110 0 0 0 1\n", extra); fclose(f);
  const int s = CtCen25Load(p, dir); if (!s) return 0;
  for (int i = 0; i < 3000 && !CtCen25Ready(s); i++) SDL_Delay(1);
  if (!CtCen25Ready(s)) return 0;
  m.valid = 1; m.w = LARG; m.bright = 15; m.tick += 7; memset(m.own, CT_MOT_BG1, sizeof m.own); m.nspr = 1; m.sprKey[0] = 1; m.sprId[0] = 20; m.sprX[0] = 100; m.sprY[0] = y - 1; m.nspx = 0;
  for (int j = 0; j < 14; j++) for (int i = 0; i < 16; i++) CtMotSpritePixel(&m, 92 + i, y - 1 - j, 255, 0, 255, CT_MOT_SPR);
  if (!CtCen25Draw(s, 0, 0, 200, &m, 0, 0, sx, sy, NULL, 0, NULL, NULL, 0, 0, LARG, K, out)) return 0;
  *fig = *seta = 0;
  for (size_t i = 0; i < sizeof out; i += 3) { const int r = out[i], g = out[i + 1], b = out[i + 2]; *fig += r > 200 && g < 40 && b > 200; *seta += r > 150 && g > 110 && b < 140 && r > b + 60; }
  return 1; }
static int falhas; static void ck(int ok, const char* q) { if (!ok) { falhas++; fprintf(stderr, "FALHOU: %s\n", q); } }
int main(int c, char** v) {
  if (c != 2) return 2;
  SDL_Init(0); SDL_setenv("CT_GPU", "0", 1); SDL_setenv("CT_CENARIO_25D", "520,0", 1);
  char p[600]; snprintf(p, sizeof p, "%s/a.webp", v[1]); FILE* f = fopen(p, "wb"); if (!f || fwrite(W, 1, sizeof W, f) != sizeof W) return 2; fclose(f);
  long f0, s0, f1, s1;
  ck(mede(v[1], "nada", "", 90, &f0, &s0) && f0 == 0 && s0 == 0, "no chão, dentro do balcão: não aparece; sem `saida`, sem seta");
  ck(mede(v[1], "apoio", "apoio 90 105 110 107 16 16\n", 90, &f1, &s1) && f1 > 14 * 16 * K * K * 8 / 10, "com `apoio`, em cima do balcão: inteira");
  ck(mede(v[1], "saida", "saida 100 150\n", 90, &f0, &s1) && s1 > 200, "`saida`: a seta no chão");
  ck(mede(v[1], "meio", "saida 100 145\n", 142, &f1, &s0) && f1 > 14 * 16 * K * K * 8 / 10 && s0 < s1, "quem pisa na seta fica por cima dela");
  ck(!mede(v[1], "ruim", "saida 100\n", 90, &f0, &s0), "`saida` pela metade: a sala é recusada");
  ck(!mede(v[1], "muitas", "saida 1 1\nsaida 2 2\nsaida 3 3\nsaida 4 4\nsaida 5 5\n", 90, &f0, &s0), "saídas demais: a sala é recusada");
  ck(!mede(v[1], "imagem1", "semluz\nimagem a.png 2 0 0 100 80 520 .002\n", 90, &f0, &s0), "`imagem` junto com peças: a sala é recusada");
  ck(!mede(v[1], "imagem2", "semluz\nimagem a.png 2 0 0 100 80 600 .002\n", 90, &f0, &s0), "`imagem` de outra câmera: a sala é recusada");
  if (!falhas) puts("ct_sala_saida: ok");
  return falhas != 0; }
