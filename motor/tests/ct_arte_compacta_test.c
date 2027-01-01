// A arte de um mod em WebP (docs/PACOTE_COMPACTO.md): CtPngReadRgba lê X.webp quando X.png não existe, e recusa arquivo quebrado.
//   cc -std=gnu11 -DCT_ARTE_COMPACTA -I motor/src -I motor/webp motor/tests/ct_arte_compacta_test.c motor/webp/src/*/*.c -lm -o t && ./t PASTA
#include "sprite_png.c"
const uint8_t* CtAssetGet(const CtAssets* a, uint32_t t, uint32_t i, uint32_t* n) { (void)a; (void)t; (void)i; (void)n; return NULL; }
int CtAssetsValidate(const uint8_t* d, long n) { (void)d; (void)n; return 0; }
static const uint8_t W[] = {82,73,70,70,76,0,0,0,87,69,66,80,86,80,56,76,63,0,0,0,47,2,64,0,16,47,160,160,109,27,166,237,30,127,188,151,134,154,182,13,152,126,45,127,186,83,97,219,54,72,97,240,255,191,68,32,105,99,244,61,249,3,248,63,136,135,246,40,246,82,17,8,4,40,99,197,3,159,68,244,63,198,11,0};   // 3 x 2, sem perdas, com transparência
static const uint8_t E[] = {255,0,0,255,0,255,0,255,0,0,255,255,9,8,7,0,1,2,3,128,250,251,252,255};
static int falhas; static void ck(int ok, const char* q) { if (!ok) { falhas++; fprintf(stderr, "FALHOU: %s\n", q); } }
static void grava(const char* p, const uint8_t* d, size_t n) { FILE* f = fopen(p, "wb"); if (!f || fwrite(d, 1, n, f) != n) exit(2); fclose(f); }
int main(int c, char** v) {
  if (c != 2) return 2;
  char png[600], webp[600]; snprintf(png, sizeof png, "%s/x.png", v[1]); snprintf(webp, sizeof webp, "%s/x.webp", v[1]); remove(png); remove(webp);
  int w = 0, h = 0; uint8_t* o = NULL;
  ck(!CtArteTem(png) && !CtPngReadRgba(png, &w, &h, &o), "nenhum dos dois: recusado");
  grava(webp, W, sizeof W);
  ck(CtArteTem(png), "o .webp responde pelo .png");
  ck(CtPngReadRgba(png, &w, &h, &o) && w == 3 && h == 2 && !memcmp(o, E, sizeof E), "os mesmos pontos, até os transparentes"); free(o); o = NULL;
  for (size_t n = 0; n < sizeof W; n++) { grava(webp, W, n); ck(!CtPngReadRgba(png, &w, &h, &o) || n + 2 > sizeof W, "arquivo cortado: recusado"); free(o); o = NULL; }
  grava(webp, W, sizeof W); grava(png, (const uint8_t*)"nada", 4);
  ck(!CtPngReadRgba(png, &w, &h, &o), "havendo .png, vale ele (e este está quebrado)");
  remove(png); remove(webp); puts(falhas ? "FALHOU" : "ok"); return falhas != 0;
}
