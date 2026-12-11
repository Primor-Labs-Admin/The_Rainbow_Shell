/* TE-16 V4: the diorama's CPU cost on a synthetic 64 x 64 room (no game
 * data): the largest map, a box in every fourth cell, 398 x 224. Prints the
 * mean and worst of 300 frames for each of the three looks. Not a pass/fail
 * on speed (machines differ); it fails only if a frame draws nothing.
 * Build: cc -std=c11 -O2 -Wall -Wextra -Werror -Imotor/src tests/rainbow/test_voxel_diorama_bench.c -lm */
#define _POSIX_C_SOURCE 199309L
#include "ct_voxel_diorama.h"
#include <stdio.h>
#include <time.h>
#define W 398
#define H 224
#define N 64
static uint8_t tex[N * 16 * N * 16 * 3], prio[N * 16 * N * 16], shape[N * N];
static uint8_t out[W * H * 3], tmp[W * H * 3], over[W * H];
static float depth[W * H];
static CtDioScene scene;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
int main(void) {
  for (size_t i = 0; i < sizeof tex; i++) tex[i] = (uint8_t)(i * 2654435761u >> 24);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) shape[y * N + x] = ((x + 2 * y) % 4 == 0) ? 1 : 0;
  CtDioRoom room = { tex, prio, shape, NULL, N, N };
  for (int k = 0; k < 3; k++) {
    CtDioStyle st = CtDioStylePreset(k);
    double total = 0, worst = 0;
    for (int f = 0; f < 300; f++) {
      double t0 = now();
      CtDioView v = { out, depth, sizeof out, W * H, W, H, 0, 0, 0, 0, 0, 0, { 1, 1, 1 }, over, sizeof over };
      if (!CtDioBuildScene(&room, &st, &scene) || !CtDioViewSetup(&v, &st, 200.0f + f, 300.0f + f) ||
          !CtDioRender(&v, &room, &scene, &st)) { printf("FALHOU: quadro %d\n", f); return 1; }
      if (st.tilt) CtDioTiltShift(&v, H / 2.0f, tmp, sizeof tmp);
      int drawn = 0; for (int i = 0; i < W * H; i++) drawn += depth[i] > 0;
      if (!drawn) { printf("FALHOU: quadro %d vazio\n", f); return 1; }
      double ms = now() - t0; total += ms; if (ms > worst) worst = ms;
    }
    printf("estilo %d: media %.3f ms, pior %.3f ms (300 quadros, %dx%d, mapa %dx%d)\n", k, total / 300, worst, W, H, N, N);
  }
  return 0;
}
