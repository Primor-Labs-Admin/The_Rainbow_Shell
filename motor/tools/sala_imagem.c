// sala_imagem.c -- uma sala 3D (src/cenario_25d.h) gravada como imagem: a cor e, ponto a ponto, a distância. Usa o próprio
// desenho do motor, com a câmera parada no meio da faixa por onde ela anda. Chamado por tools/sala_em_imagem.py.
//   sala_imagem PASTA relevo_x.txt X D SAIDA DIST   ->  SAIDA0.cor (RGB) e SAIDA0.z (16 bits) da sala; SAIDA<n> de cada `quando`; na tela: as medidas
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
  if (c != 7) return 2;
  char dd[32]; snprintf(dd, sizeof dd, "%d,0", atoi(v[6]));
  SDL_Init(0); SDL_setenv("CT_CENARIO_25D", dd, 1); CtCen25On();
  char p[4096]; snprintf(p, sizeof p, "%s/%s", v[1], v[2]);
  if (!parse(0, p, v[1]) || g_set[0].iz) { fprintf(stderr, "não li %s\n", p); return 1; }
  if (!g_set[0].dark) { fprintf(stderr, "%s: usa a luz do jogo\n", p); return 1; }
  const double T = atof(v[3]), D = atof(v[4]), q = M_SQRT1_2; const int n = g_set[0].n;
  Cam cam = { T, D, 1, 0, 0, -q, q, 0, -q, -q, 0, 0, g_dist * K }; double x0 = 1e9, x1 = -1e9, y0 = 1e9, y1 = -1e9;
  for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) { const Pt a = project(&cam, &g_set[0].q[i].v[j]); x0 = fmin(x0, a.x); x1 = fmax(x1, a.x); y0 = fmin(y0, a.y); y1 = fmax(y1, a.y); }
  const int CX = (int)ceil(-x0) + 1, CY = (int)ceil(-y0) + 1, W = CX + (int)ceil(x1) + 1, H = CY + (int)ceil(y1) + 1, w = W * SS, h = H * SS;
  cam.cx = CX * SS; cam.cy = CY * SS; cam.F *= SS;
  uint8_t* room = malloc((size_t)w * h * 3); float* z = malloc((size_t)w * h * sizeof *z); Pt (*gp)[4] = malloc(n * sizeof *gp); float (*gy)[2] = malloc(n * sizeof *gy); uint8_t* cor = malloc((size_t)W * H * 3); uint16_t* dist = malloc((size_t)W * H * 2); if (!room || !z || !gp || !gy || !cor || !dist) return 1;
  uint8_t on[CONDS + 1]; memset(on, 1, sizeof on); Place pl = { 0, w, h, on, &cam, gp, gy }; placeRows(&pl, 0, (n + PLACE - 1) / PLACE);
  const Tex at = { g_set[0].px, g_set[0].w, g_set[0].h, g_set[0].w, NULL, NULL, 0, 1 }; double top = 0;
  for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) top = fmax(top, gp[i][j].iz);
  printf("%d %d %d %d %d %.3f %.3f %.17g %.17g\n", W, H, K, CX, CY, T, D, g_dist, top);
  for (int q0 = 0; q0 <= g_set[0].nc; q0++) {            // (0: o que está sempre lá; depois, cada `quando` sozinho, recortado)
    double bx0 = 1e9, bx1 = -1, by0 = 1e9, by1 = -1; int any = 0;
    for (int i = 0; i < n; i++) if (g_set[0].q[i].cond == q0) { any = 1; for (int j = 0; j < 4; j++) { bx0 = fmin(bx0, gp[i][j].x); bx1 = fmax(bx1, gp[i][j].x); by0 = fmin(by0, gp[i][j].y); by1 = fmax(by1, gp[i][j].y); } }
    if (q0 && !any) continue;
    int X0 = 0, Y0 = 0, X1 = W, Y1 = H; if (q0) { X0 = (int)fmax(0, floor(bx0 / SS)); Y0 = (int)fmax(0, floor(by0 / SS)); X1 = (int)fmin(W, ceil(bx1 / SS) + 1); Y1 = (int)fmin(H, ceil(by1 / SS) + 1); }
    for (int y = Y0 * SS; y < Y1 * SS; y++) for (int x = X0 * SS; x < X1 * SS; x++) { const size_t i = (size_t)y * w + x; room[i * 3] = 24; room[i * 3 + 1] = room[i * 3 + 2] = 8; z[i] = 0; }
    for (int i = 0; i < n; i++) if (g_set[0].q[i].cond == q0 && gy[i][0] <= gy[i][1]) { const Pt* g = gp[i]; const int lu = g_set[0].q[i].lum; tri(&g[0], &g[1], &g[2], &at, lu, NULL, w, Y0 * SS, Y1 * SS, room, z, 0); tri(&g[0], &g[2], &g[3], &at, lu, NULL, w, Y0 * SS, Y1 * SS, room, z, 0); }
    size_t m = 0; for (int y = Y0; y < Y1; y++) for (int x = X0; x < X1; x++, m++) { int s[3] = { 0 }, k = 0; const float zc = z[(size_t)(y * SS + SS / 2) * w + x * SS + SS / 2];
      for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) { const size_t o = (size_t)(y * SS + j) * w + x * SS + i; if (q0 && z[o] <= 0) continue; k++; for (int e = 0; e < 3; e++) s[e] += room[o * 3 + e]; }   // (a borda de um recorte não leva o fundo junto)
      for (int e = 0; e < 3; e++) cor[m * 3 + e] = (uint8_t)(k ? (s[e] + k / 2) / k : 0);
      dist[m] = (uint16_t)(zc / top * 65535 + .5); }
    snprintf(p, sizeof p, "%s%d.cor", v[5], q0); FILE* a = fopen(p, "wb"); snprintf(p, sizeof p, "%s%d.z", v[5], q0); FILE* b = fopen(p, "wb"); if (!a || !b) return 1;
    if (fwrite(cor, 3, m, a) != m || fwrite(dist, 2, m, b) != m || fclose(a) | fclose(b)) return 1;
    if (q0) printf("%d %d %d %d %d\n", q0, X0, Y0, X1 - X0, Y1 - Y0); }
  return 0;
}
