/* A imagem num arquivo só (src/ct_quadro_fixo.h).
 *   t PASTA            as conferências, com um leitor em C no mesmo processo
 *   t PASTA N MS W H   só escreve N imagens de W x H, uma a cada MS: o lado do motor do teste do Abalone (test_quadro_fixo.gd) */
#include "ct_quadro_fixo.h"
#include "ct_te_minimap.h"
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
/* Os avisos e o tema: no Windows vêm de uma listagem da pasta que vale alguns ms; nenhum aviso se perde, e o tema troca na hora. */
static void avisos(void) {
  char p[4096]; OK(CtEmbedPath("pause", p)); unlink(p);
  OK(!CtEmbedTake("pause")); OK(!CtEmbedTake("quit"));
  OK(CtEmbedWrite("pause", "pause.tmp", "1", 1, NULL, 0) && CtEmbedTake("pause") && !CtEmbedTake("pause"));       /* escrito por este processo: já na pergunta seguinte */
  for (int i = 0; i < 20; i++) {                                                                              /* escrito pelo outro lado: no quadro seguinte */
    CtEmbedTake("pause"); FILE* f = fopen(p, "wb"); OK(f != NULL); if (f) { fputc('1', f); fclose(f); }
    dorme(8); OK(CtEmbedTake("pause")); OK(!CtEmbedTake("pause"));
  }
#ifdef _WIN32
  _putenv_s("TRS_UI_THEME", "abalone"); _putenv_s("TRS_UI_ABALONE", "1"); _putenv_s("TRS_EMBEDDED", "1");
#else
  setenv("TRS_UI_THEME", "abalone", 1); setenv("TRS_UI_ABALONE", "1", 1); setenv("TRS_EMBEDDED", "1", 1);
#endif
  OK(CtTeUiTema() == 'A' && CtTeUiJanela() == 0);
  for (int i = 0; i < 6; i++) {
    char r[7] = "TRST1M", j[10] = "TRSJ11778"; r[5] = "MER"[i % 3]; j[8] = (char)('0' + i);
    OK(CtEmbedWrite("ui-theme", "ui-theme.tmp", r, 6, NULL, 0) && CtTeUiTema() == r[5]); OK(CtEmbedWrite("ui-janela", "ui-janela.tmp", j, 9, NULL, 0) && CtTeUiJanela() == 1770 + i);
    if (i & 1) dorme(260);                                                                                    /* (já assentado: a resposta guardada) */
    OK(CtTeUiTema() == r[5] && CtTeUiTema() == r[5] && CtTeUiJanela() == 1770 + i);
  }
  if (CtEmbedPath("ui-theme", p)) unlink(p);
  dorme(120); OK(CtTeUiTema() == 'A'); if (CtEmbedPath("ui-janela", p)) unlink(p);
  dorme(120); OK(CtTeUiJanela() == 0);
}
/* Os botões: cada toque chega uma vez, no quadro seguinte, e o segurado continua segurado com o arquivo parado. */
static void botoes(void) {
  CtEmbedInput in = { { 0 }, 0, 0 }; uint8_t b[CT_EMBED_INPUT_SIZE] = { 'T', 'A', 'I', '1' }; uint32_t n[12] = { 0 };
  OK(CtEmbedWrite("input", "input.tmp", b, sizeof b, NULL, 0) && CtEmbedReadInput(&in, 0) && !in.level && !in.edges);
  for (int i = 0; i < 24; i++) {
    const int k = i % 12; n[k]++; CtEmbedLe32(b + 4, 1u << k); CtEmbedLe32(b + 8 + 4 * k, n[k]);
    { char p[4096], t[4096]; OK(CtEmbedPath("input", p) && CtEmbedPath("t", t)); FILE* f = fopen(t, "wb"); if (f) { fwrite(b, 1, sizeof b, f); fclose(f); } unlink(p); OK((rename)(t, p) == 0); }   /* como o Godot: por fora do motor */
    dorme(i % 8 == 7 ? 230 : 8);
    OK(CtEmbedReadInput(&in, 0) && in.level == 1u << k && in.edges == 1u << k);                /* o toque */
    for (int j = 0; j < 3; j++) OK(CtEmbedReadInput(&in, 0) && in.level == 1u << k && !in.edges);   /* segurado, sem tocar de novo */
  }
  OK(CtEmbedReadInput(&in, 1) && !in.level && !in.edges);
  { char p[4096]; if (CtEmbedPath("input", p)) unlink(p); }
}
int main(int argc, char** argv) {
  if (argc != 2 && argc != 6) return 2;
#ifdef _WIN32
  _putenv_s("TRS_SESSION_DIR", argv[1]);
#else
  setenv("TRS_SESSION_DIR", argv[1], 1);
#endif
  uint8_t h[32], t[16], v[32]; CtQuadroFixo q = { -1, 0, 0, 0, NULL, NULL };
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
  CtQuadroFixo outro = { -1, 0, 0, 0, NULL, NULL }; OK(!CtQuadroPoe(&outro, h, px, 300) && outro.desistiu);
  /* os dados da interface: mesmo formato, outro nome, sem mexer na imagem */
  CtQuadroFixo tx = { -1, 0, 0, 0, "textos", NULL }; uint8_t ht[32] = { 'T', 'U', 'F', '1' }; CtEmbedLe32(ht + 4, 5); CtEmbedLe32(ht + 8, 300);
  OK(CtQuadroPoe(&tx, ht, px, 300) && le("textos0", CT_QUADRO_INICIO + (long)tx.lugar, v, 32) == 32 && !memcmp(v, ht, 32)); CtQuadroFecha(&tx); { char p[4096]; if (CtEmbedPath("textos0", p)) unlink(p); }
  avisos();
  botoes();
  some(); printf("quadro fixo: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
