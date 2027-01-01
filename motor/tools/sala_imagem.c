// sala_imagem.c -- uma sala 3D (src/cenario_25d.h) gravada como imagem: a cor e, ponto a ponto, a distância. Usa o próprio
// desenho do motor, com a câmera parada no meio da faixa por onde ela anda. Chamado por tools/sala_em_imagem.py.
//   sala_imagem PASTA relevo_x.txt X D SAIDA   ->  SAIDA.ppm (cor), SAIDA.z (16 bits), e na tela: medidas e a linha `imagem`
// Compilar (da raiz do repositório; precisa do SDL2):
//   gcc -O3 -DNDEBUG -DCT_ARTE_COMPACTA -I motor/src -I motor/webp $(sdl2-config --cflags) motor/tools/sala_imagem.c motor/src/{cenario_hd,cenario_gpu,mapa_25d,sprite_png,sprite_hd,viagem_3d,vis25d}.c motor/webp/src/*/*.c $(sdl2-config --libs) -lm -ldl -o sala_imagem
#include "../src/cenario_25d.c"
#include "../src/assets.h"
#include "../src/scene.h"
const uint8_t* CtAssetGet(const CtAssets* a, uint32_t t, uint32_t i, uint32_t* n) { (void)a; (void)t; (void)i; (void)n; return NULL; }   // (os dados do jogo não entram aqui)
int CtAssetsValidate(const uint8_t* d, long n) { (void)d; (void)n; return 0; }
int CtComposeSpriteBox(const uint8_t* b, uint32_t n, int f, uint8_t* o, uint8_t* p, int* x) { (void)b; (void)n; (void)f; (void)o; (void)p; (void)x; return 0; }
enum { K = 4, SS = 3 };
int main(int c, char** v) {
  if (c != 6) return 2;
  SDL_Init(0); SDL_setenv("CT_CENARIO_25D", "520,0", 1); CtCen25On();
  char p[4096]; snprintf(p, sizeof p, "%s/%s", v[1], v[2]);
  if (!parse(0, p, v[1]) || g_set[0].iz) { fprintf(stderr, "não li %s\n", p); return 1; }
  if (g_set[0].nc || !g_set[0].dark) { fprintf(stderr, "%s: tem partes que mudam (`quando`) ou usa a luz do jogo\n", p); return 1; }
  const double T = atof(v[3]), D = atof(v[4]), q = M_SQRT1_2; const int n = g_set[0].n;
  Cam cam = { T, D, 1, 0, 0, -q, q, 0, -q, -q, 0, 0, g_dist * K }; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
  for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) { const Pt a = project(&cam, &g_set[0].q[i].v[j]); x0 = fmin(x0, a.x); x1 = fmax(x1, a.x); y0 = fmin(y0, a.y); y1 = fmax(y1, a.y); }
  const int CX = (int)ceil(-x0) + 1, CY = (int)ceil(-y0) + 1, W = CX + (int)ceil(x1) + 1, H = CY + (int)ceil(y1) + 1, w = W * SS, h = H * SS;
  cam.cx = CX * SS; cam.cy = CY * SS; cam.F *= SS;
  uint8_t* room = malloc((size_t)w * h * 3); float* z = malloc((size_t)w * h * sizeof *z); Pt (*gp)[4] = malloc(n * sizeof *gp); float (*gy)[2] = malloc(n * sizeof *gy); int* vis = malloc(n * sizeof *vis); if (!room || !z || !gp || !gy || !vis) return 1;
  const uint8_t on[1] = { 1 }; Place pl = { 0, w, h, on, &cam, gp, gy }; placeRows(&pl, 0, (n + PLACE - 1) / PLACE);
  for (size_t i = 0; i < (size_t)w * h; i++) { room[i * 3] = 24; room[i * 3 + 1] = room[i * 3 + 2] = 8; z[i] = 0; }
  const Tex at = { g_set[0].px, g_set[0].w, g_set[0].h, g_set[0].w, NULL, NULL, 0, 1 };
  for (int i = 0; i < n; i++) if (gy[i][0] <= gy[i][1]) { const Pt* g = gp[i]; const int lu = g_set[0].q[i].lum; tri(&g[0], &g[1], &g[2], &at, lu, NULL, w, 0, h, room, z, 0); tri(&g[0], &g[2], &g[3], &at, lu, NULL, w, 0, h, room, z, 0); }
  double top = 0; for (size_t i = 0; i < (size_t)w * h; i++) top = fmax(top, z[i]);
  snprintf(p, sizeof p, "%s.ppm", v[5]); FILE* a = fopen(p, "wb"); snprintf(p, sizeof p, "%s.z", v[5]); FILE* b = fopen(p, "wb"); if (!a || !b) return 1;
  fprintf(a, "P6\n%d %d\n255\n", W, H);
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int s[3] = { SS * SS / 2, SS * SS / 2, SS * SS / 2 }; uint8_t o[3];
    for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) for (int e = 0; e < 3; e++) s[e] += room[((size_t)(y * SS + j) * w + x * SS + i) * 3 + e];
    for (int e = 0; e < 3; e++) o[e] = (uint8_t)(s[e] / (SS * SS)); fwrite(o, 1, 3, a);
    const uint16_t t = (uint16_t)(z[(size_t)(y * SS + SS / 2) * w + x * SS + SS / 2] / top * 65535 + .5); fwrite(&t, 2, 1, b); }
  if (fclose(a) | fclose(b)) return 1;
  printf("%d %d %d %d %d %.3f %.3f %.17g %.17g\n", W, H, K, CX, CY, T, D, g_dist, top); return 0;
}
