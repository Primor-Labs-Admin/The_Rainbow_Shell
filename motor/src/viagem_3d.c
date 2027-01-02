// viagem_3d.c -- see viagem_3d.h
#include "viagem_3d.h"
#include <SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sprite_png.h"
#include "vis25d.h"
enum { FR = 128, PN = 320, PC = 16, TW = 1044, TH = 448, TC = 4, TS = 4, TF = FR / TS };   // (the journey: TS sheets of TF frames)
CtGwarpLook g_viagem;
static char g_dir[1024]; static uint8_t *g_p, *g_t[TS]; static SDL_atomic_t g_pOk, g_tOk, g_tBusy; static Uint32 g_tUsed; static int g_tFail;
static uint8_t* sheet(const char* name, int fw, int fh, int cols, int n) {   // the frames one after the other, RGB
  char p[1200]; int w = 0, h = 0; uint8_t* a = NULL; snprintf(p, sizeof p, "%s/%s", g_dir, name); if (!CtArteTem(p)) return NULL;
  uint8_t* o = NULL; const int rows = (n + cols - 1) / cols;
  if (CtPngReadRgba(p, &w, &h, &a) && w == fw * cols && h == fh * rows && (o = (uint8_t*)malloc((size_t)n * fw * fh * 3)))
    for (int i = 0; i < n; i++) for (int y = 0; y < fh; y++) { const uint8_t* s = a + (((size_t)(i / cols) * fh + y) * w + (size_t)(i % cols) * fw) * 4; uint8_t* d = o + ((size_t)i * fh + y) * fw * 3;
      for (int x = 0; x < fw; x++) { d[x * 3] = s[x * 4]; d[x * 3 + 1] = s[x * 4 + 1]; d[x * 3 + 2] = s[x * 4 + 2]; } }
  free(a); if (!o) fprintf(stderr, "[viagem-3d] RECUSADA: %s\n", name); return o;
}
static uint8_t* g_orb; static SDL_atomic_t g_orbOk;            // (the closed gate, a small sphere: 64 frames of 128 x 128 RGBA, 8 a row)
static void readOrb(void) {
  char p[1200]; int w = 0, h = 0; uint8_t* a = NULL; snprintf(p, sizeof p, "%s/esfera_3d.png", g_dir); if (!CtArteTem(p)) return;
  uint8_t* o = NULL; if (CtPngReadRgba(p, &w, &h, &a) && w == 1024 && h == 1024 && (o = (uint8_t*)malloc((size_t)w * h * 4)))
    for (int i = 0; i < 64; i++) for (int y = 0; y < 128; y++) memcpy(o + ((size_t)i * 128 + y) * 512, a + (((size_t)(i / 8) * 128 + y) * 1024 + (size_t)(i % 8) * 128) * 4, 512);
  free(a); if (!o) { fprintf(stderr, "[viagem-3d] RECUSADA: esfera_3d.png\n"); return; } g_orb = o; SDL_AtomicSet(&g_orbOk, 1);
}
const uint8_t* CtViagemOrb(long tick) { return SDL_AtomicGet(&g_orbOk) ? g_orb + (size_t)((tick >> 1) & 63) * 128 * 128 * 4 : NULL; }
static int readGate(void* v) { (void)v; readOrb(); g_p = sheet("portal_3d.png", PN, PN, PC, FR); SDL_AtomicSet(&g_pOk, g_p != NULL); return 0; }
static int readSheet(void* v) { const int i = (int)(intptr_t)v; char n[32]; snprintf(n, sizeof n, "viagem_3d_%d.png", i + 1); g_t[i] = sheet(n, TW, TH, TC, TF); if (g_t[i]) SDL_AtomicAdd(&g_tOk, 1); SDL_AtomicAdd(&g_tBusy, -1); return 0; }
void CtViagemLoad(const char* dir) { static int once; if (once++) return; snprintf(g_dir, sizeof g_dir, "%s", dir); SDL_Thread* t = SDL_CreateThread(readGate, "portal3d", NULL); if (t) SDL_DetachThread(t); }
// the journey's 180 MB stand only around a journey: read when a gate opens, let go half a minute after the last use
void CtViagemWant(void) {
  g_tUsed = SDL_GetTicks(); if (!g_dir[0] || SDL_AtomicGet(&g_tBusy) || SDL_AtomicGet(&g_tOk)) return; if (g_tFail > 2) return;
  int any = 0; for (int i = 0; i < TS; i++) any |= g_t[i] != NULL; if (any) return;
  g_tFail++; SDL_AtomicSet(&g_tBusy, TS); for (int i = 0; i < TS; i++) { SDL_Thread* t = SDL_CreateThread(readSheet, "viagem3d", (void*)(intptr_t)i); if (t) SDL_DetachThread(t); else SDL_AtomicAdd(&g_tBusy, -1); }
}
void CtViagemRest(void) {
  if (SDL_AtomicGet(&g_tBusy) || !SDL_AtomicGet(&g_tOk) || SDL_GetTicks() - g_tUsed < 30000) return;
  for (int i = 0; i < TS; i++) { free(g_t[i]); g_t[i] = NULL; } SDL_AtomicSet(&g_tOk, 0);
}
static int lumOf(const uint8_t* c) { return c[0] * 3 + c[1] * 6 + c[2]; }
const uint8_t* CtViagemGate(const uint8_t* rgb, int n) {
  static uint8_t px[PN * PN * 4]; static float col[3][3]; static int tick, fresh = 1; static Uint32 last;
  if (!SDL_AtomicGet(&g_pOk) || n <= 0) return NULL;
  CtViagemWant();
  // the darkest, the middle and the lightest of the game's disc, followed smoothly
  int hist[2561] = { 0 }; for (int i = 0; i < n; i++) hist[lumOf(rgb + i * 3)]++;
  int cut[4]; const double at[4] = { .22, .40, .62, .82 }; for (int q = 0, acc = 0, l = 0; q < 4; q++) { while (l < 2560 && acc + hist[l] < at[q] * n) acc += hist[l++]; cut[q] = l; }
  double s[3][3] = { { 0 } }; int m[3] = { 0 }; for (int i = 0; i < n; i++) { const int l = lumOf(rgb + i * 3); const int in[3] = { l <= cut[0], l >= cut[1] && l <= cut[2], l >= cut[3] }; for (int k = 0; k < 3; k++) if (in[k]) { m[k]++; for (int c = 0; c < 3; c++) s[k][c] += rgb[i * 3 + c]; } }
  const Uint32 now = SDL_GetTicks(); if (now - last > 500) fresh = 1; last = now;
  for (int k = 0; k < 3; k++) for (int c = 0; c < 3; c++) { const float v = m[k] ? (float)(s[k][c] / m[k]) : col[k][c]; col[k][c] = fresh ? v : col[k][c] + (v - col[k][c]) * .15f; } fresh = 0;
  uint8_t ramp[256][3]; for (int i = 0; i < 256; i++) for (int c = 0; c < 3; c++) { const float e = i / 127.5f; ramp[i][c] = (uint8_t)(e < 1 ? col[0][c] + (col[1][c] - col[0][c]) * e : col[1][c] + (col[2][c] - col[1][c]) * (e - 1)); }
  const uint8_t* a = g_p + (size_t)(tick++ & (FR - 1)) * PN * PN * 3;
  for (int i = 0; i < PN * PN; i++, a += 3) { const uint8_t* q = ramp[a[0]]; const int w = a[1]; uint8_t* o = px + i * 4;
    for (int c = 0; c < 3; c++) o[c] = (uint8_t)(q[c] + (255 - q[c]) * w / 255); o[3] = a[2]; }
  return px;
}
static float g_tint[3] = { .6f, .3f, 1 };
void CtViagemTint(const uint8_t* pic) {
  int hist[511] = { 0 }, lit = 0, cut = 510, n = 0; double s[3] = { 0 };
  for (int i = 0; i < 256 * 224; i++) { const uint8_t* c = pic + i * 3; if (c[0] | c[1] | c[2]) { lit++; hist[c[0] + c[1]]++; } }
  if (lit < 400) { if (g_viagem.frames < 4) { g_tint[0] = .6f; g_tint[1] = .3f; g_tint[2] = 1; } return; }
  for (int acc = 0; cut > 0 && (acc += hist[cut]) < lit * 4 / 100; ) cut--;
  for (int i = 0; i < 256 * 224; i++) { const uint8_t* c = pic + i * 3; if ((c[0] | c[1] | c[2]) && c[0] + c[1] >= cut) { n++; for (int k = 0; k < 3; k++) s[k] += c[k]; } }
  const double top = fmax(s[0], fmax(s[1], s[2])); if (!n || top <= 0) return;
  for (int k = 0; k < 3; k++) { const float v = (float)(s[k] / top); g_tint[k] += (v - g_tint[k]) * .12f; }
}
// (as linhas do tunel, repartidas como as do cenario: vis25d.h Ct25dRun)
typedef struct { const uint8_t* A; const uint8_t (*lut)[256][3]; const float* bolt; uint8_t* out; double R, soft; int W, H, x0, disc, lit; } TunelLinhas;
static void tunelLinhas(void* ctx, int Y0, int Y1) {
  const TunelLinhas* const J = (const TunelLinhas*)ctx; const uint8_t* const A = J->A; const uint8_t (*const lut)[256][3] = J->lut; const float* const bolt = J->bolt;
  uint8_t* const out = J->out; const double R = J->R, soft = J->soft; const int W = J->W, H = J->H, x0 = J->x0, disc = J->disc, lit = J->lit;
  for (int y = Y0; y < Y1; y++) { const int sy = y >> 1, ny = y & 1 ? (sy + 1 < TH ? sy + 1 : sy) : (sy ? sy - 1 : 0); uint8_t* o = out + (size_t)y * W * 3; const float dy = y + .5f - H * .5f;
    const uint8_t *a = A + ((size_t)sy * TW + x0) * 3, *b = A + ((size_t)ny * TW + x0) * 3; uint16_t row[(TW + 2) * 3]; const int n = W / 2;   // (twice the art's size, bilinear: down the rows, then along)
    for (int i = 0; i < n * 3; i++) row[i + 3] = (uint16_t)(3 * a[i] + b[i]); for (int c = 0; c < 3; c++) { row[c] = row[3 + c]; row[(n + 1) * 3 + c] = row[n * 3 + c]; }
    for (int x = 0; x < W; x++, o += 3) { const uint16_t *p = row + 3 + (x >> 1) * 3, *q = x & 1 ? p + 3 : p - 3; const uint8_t *l0 = lut[0][(3 * p[0] + q[0] + 8) >> 4], *l1 = lut[1][(3 * p[1] + q[1] + 8) >> 4], *l2 = lut[2][(3 * p[2] + q[2] + 8) >> 4];
      int v[3]; for (int c = 0; c < 3; c++) v[c] = 255 - (int)((unsigned)(l0[c] * l1[c] * l2[c]) / 65025u);
      if (disc) { const float dx = x + .5f - W * .5f, d = sqrtf(dx * dx + dy * dy); float in = ((float)R - d) / soft + .5f; in = in < 0 ? 0 : in > 1 ? 1 : in; if (disc != 3) in = 1 - in;
        const float e = fabsf((float)R - d), rim = e < 90 ? .75f * expf(-e / 16) : 0; for (int c = 0; c < 3; c++) v[c] = (int)((255 - (255 - v[c]) * (1 - rim * bolt[c])) * in); }
      for (int c = 0; c < 3; c++) o[c] = (uint8_t)(lit == 15 ? v[c] : v[c] * lit / 15); } }
}
int CtViagemDraw(int w, uint8_t* out) {
  const CtGwarpLook* g = &g_viagem; const int W = w * 4, H = TH * 2; CtViagemWant(); if (SDL_AtomicGet(&g_tBusy) || SDL_AtomicGet(&g_tOk) != TS || W / 2 > TW) return 0;
  g_tFail = 0;
  if (g->inidisp & 0x80 || !(g->inidisp & 15) || (g->sel & 0x0C)) { memset(out, 0, (size_t)W * H * 3); return 1; }
  const Uint64 t0 = SDL_GetPerformanceCounter();
  // the bolts take the program's colour of the moment, the walls a deep blue with a little of it
  static uint8_t lut[3][256][3]; const float fr = g_tint[0], fg = g_tint[1], fb = g_tint[2]; const int lit = g->inidisp & 15;
  const float bolt[3] = { .10f + .90f * fr, .10f + .90f * fg, .10f + .90f * fb }, wall[3] = { .03f + fr * .22f, .02f + fg * .22f, .78f }, spark[3] = { .92f, .96f, 1 };
  for (int i = 0; i < 256; i++) for (int c = 0; c < 3; c++) { lut[0][i][c] = (uint8_t)(255 - 255 * powf(i > 26 ? (i - 26) / 229.f : 0, 1.3f) * bolt[c]); lut[1][i][c] = (uint8_t)(255 - 215 * powf(i / 255.f, 1.9f) * wall[c]); lut[2][i][c] = (uint8_t)(255 - 255 * powf(i > 30 ? (i - 30) / 225.f : 0, 1.2f) * spark[c]); }
  const int f = g->frames & (FR - 1); const uint8_t* A = g_t[f / TF] + (size_t)(f % TF) * TW * TH * 3;
  const int x0 = (TW - W / 2) / 2; const double R = g->r * sqrt(W * .5 * W * .5 + H * .5 * H * .5) / 127.0, soft = 6.f; const int disc = g->sel & 3;
  { const TunelLinhas J = { A, (const uint8_t (*)[256][3])lut, bolt, out, R, soft, W, H, x0, disc, lit }; Ct25dRun(tunelLinhas, (void*)&J, H); }
  if (getenv("CT_CENARIO_HD_LOG")) { static Uint64 sum; static int n; sum += SDL_GetPerformanceCounter() - t0; if (++n == 120) { fprintf(stderr, "[viagem-3d] %.2f ms por quadro\n", sum * 1e3 / SDL_GetPerformanceFrequency() / n); sum = 0; n = 0; } }
  return 1;
}
