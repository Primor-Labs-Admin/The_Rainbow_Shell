/* A imagem num arquivo só (src/ct_quadro_fixo.h).
 *   t PASTA            as conferências, com um leitor em C no mesmo processo
 *   t PASTA N MS W H   só escreve N imagens de W x H, uma a cada MS: o lado do motor do teste do Abalone (test_quadro_fixo.gd) */
#include "ct_quadro_fixo.h"
#include <time.h>
#ifdef _WIN32
#include <windows.h>
static void dorme(int ms) { Sleep((DWORD)ms); }
#else
static void dorme(int ms) { const struct timespec t = { ms / 1000, (ms % 1000) * 1000000L }; nanosleep(&t, NULL); }
#endif
static int falhas, feitos;
#define OK(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static void cab(uint8_t h[32], uint32_t seq, uint32_t w, uint32_t a) { memcpy(h, "TAF2", 4); CtEmbedLe32(h + 4, seq); CtEmbedLe32(h + 8, w); CtEmbedLe32(h + 12, a); CtEmbedLe32(h + 16, w); CtEmbedLe32(h + 20, a); CtEmbedLe32(h + 24, 1000); CtEmbedLe32(h + 28, 0); }
static size_t le(const char* nome, long onde, void* out, size_t n) { char p[4096]; if (!CtEmbedPath(nome, p)) return 0; FILE* f = fopen(p, "rb"); if (!f) return 0; fseek(f, onde, SEEK_SET); n = fread(out, 1, n, f); fclose(f); return n; }
static void some(void) { char p[4096], n[16]; for (int i = 0; i < CT_QUADRO_GERACOES; i++) { snprintf(n, sizeof n, "quadros%d", i); if (CtEmbedPath(n, p)) unlink(p); } }
int main(int argc, char** argv) {
  if (argc != 2 && argc != 6) return 2;
#ifdef _WIN32
  _putenv_s("TRS_SESSION_DIR", argv[1]);
#else
  setenv("TRS_SESSION_DIR", argv[1], 1);
#endif
  uint8_t h[32], t[16], v[32]; CtQuadroFixo q = { -1, 0, 0, 0 };
  if (argc == 6) {
    const int n = atoi(argv[2]), ms = atoi(argv[3]), w = atoi(argv[4]), a = atoi(argv[5]); uint8_t* px = (uint8_t*)malloc((size_t)w * a * 12);
    for (int i = 1; i <= n; i++) {                       /* (na metade a imagem dobra de lado: o motor troca de arquivo) */
      const int k = i > n / 2 ? 2 : 1; const size_t b = (size_t)w * k * a * k * 3; memset(px, i % 251, b); cab(h, (uint32_t)i, (uint32_t)(w * k), (uint32_t)(a * k));
      if (!CtQuadroPoe(&q, h, px, b)) { printf("nao publicou %d\n", i); return 1; }
      if (ms > 0) dorme(ms);
    }
    dorme(200); free(px); return 0;
  }
  some();
  static uint8_t px[300000], r[300000];
  memset(px, 7, sizeof px); cab(h, 1, 10, 10); OK(CtQuadroPoe(&q, h, px, 300));
  OK(le("quadros0", 0, t, 16) == 16 && !memcmp(t, "TAF3", 4) && CtEmbedU32(t + 4) == 1 && CtEmbedU32(t + 8) == 0 && CtEmbedU32(t + 12) == q.lugar);
  OK(le("quadros0", CT_QUADRO_INICIO + (long)q.lugar, v, 32) == 32 && !memcmp(v, h, 32));
  OK(le("quadros0", CT_QUADRO_INICIO + (long)q.lugar + 32, r, 300) == 300 && !memcmp(r, px, 300));
  /* a seguinte vai para outro lugar e não toca na anterior */
  memset(px, 9, sizeof px); cab(h, 2, 10, 10); OK(CtQuadroPoe(&q, h, px, 300)); OK(le("quadros0", CT_QUADRO_INICIO + (long)q.lugar + 32, r, 300) == 300 && r[0] == 7 && r[299] == 7);
  /* cresceu: outro arquivo, e o velho aponta para ele */
  const size_t lugar = q.lugar; cab(h, 3, 300, 300); OK(CtQuadroPoe(&q, h, px, 270000) && q.geracao == 1 && q.lugar > lugar);
  OK(le("quadros0", 0, t, 16) == 16 && CtEmbedU32(t + 8) == 2); OK(le("quadros1", 0, t, 16) == 16 && CtEmbedU32(t + 4) == 3 && CtEmbedU32(t + 8) == 0);
  /* encolheu: fica no mesmo */
  cab(h, 4, 10, 10); OK(CtQuadroPoe(&q, h, px, 300) && q.geracao == 1);
  /* a escrita falha (arquivo fechado por baixo): desiste de vez, sem derrubar nada */
  close(q.fd); cab(h, 5, 10, 10);
#ifndef _WIN32
  OK(!CtQuadroPoe(&q, h, px, 300) && q.desistiu && !CtQuadroPoe(&q, h, px, 300));
#endif
  /* já existe um arquivo com o nome, que não é nosso: não usa */
  CtQuadroFixo outro = { -1, 0, 0, 0 }; OK(!CtQuadroPoe(&outro, h, px, 300) && outro.desistiu);
  some(); printf("quadro fixo: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
