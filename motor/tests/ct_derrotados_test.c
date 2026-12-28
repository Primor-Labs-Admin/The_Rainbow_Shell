// The beaten-enemies file (src/ct_derrotados.h): one record per save, found by the save's bytes.
// cc -o X tests/ct_derrotados_test.c -Isrc -I. && ./X <empty folder, absolute path>
#include "ct_derrotados.h"
static int ok, bad;
static void ck(int c, const char* n) { if (c) ok++; else { bad++; printf("FALHA %s\n", n); } }
int main(int argc, char** argv) {
  if (argc < 2) return 2;
  char bat[4096], rec[4096], path[4096], inv[4200];
  snprintf(bat, sizeof bat, "%s/ct_sram.srm", argv[1]); snprintf(rec, sizeof rec, "%s/recuperacao.srm", argv[1]);
  ck(CtDerrPath(bat, path, sizeof path) && !CtDerrPath("ct_sram.srm", inv, sizeof inv), "caminho ao lado do save, só absoluto");
  uint8_t sram[0x2000], a[32], b[32], c[32], x[32], y[32], r[32];
  for (int i = 0; i < 0x2000; i++) sram[i] = (uint8_t)(i * 7 + (i >> 8));
  memcpy(sram + 0x1400, sram, 0xA00);                         // slot 2 = a copy of slot 0
  ck(CtTeMapSlotIdentity(sram, sizeof sram, 0, a) && CtTeMapSlotIdentity(sram, sizeof sram, 1, b) && CtTeMapSlotIdentity(sram, sizeof sram, 2, c), "identidade");
  memset(x, 0, 32); x[3] = 0x41; memset(y, 0, 32); y[31] = 0x80;
  ck(CtDerrLoad(bat, a, r) == 0 && !r[3], "sem arquivo, lista vazia");
  ck(CtDerrStore(bat, a, x) && CtDerrStore(bat, b, y), "grava");
  ck(CtDerrLoad(bat, a, r) == 1 && !memcmp(r, x, 32) && CtDerrLoad(bat, b, r) == 1 && !memcmp(r, y, 32), "cada save com a sua");
  ck(CtDerrLoad(bat, c, r) == 1 && !memcmp(r, x, 32), "o save copiado para outro lugar leva a lista");
  ck(CtDerrLoad(rec, a, r) == 1 && !memcmp(r, x, 32), "a sessão de recuperação acha a lista");
  sram[5] ^= 1; CtTeMapSlotIdentity(sram, sizeof sram, 0, c);
  memset(r, 0xFF, 32); ck(CtDerrLoad(bat, c, r) == 0 && !r[0], "um save que não conhece começa vazio");
  ck(CtDerrStore(bat, a, y) && CtDerrLoad(bat, a, r) == 1 && !memcmp(r, y, 32), "regravar troca");
  struct stat st; ck(!stat(path, &st) && st.st_size == 16 + 2 * CT_DERR_REC, "sem registro repetido");
  FILE* f = fopen(path, "r+b"); fseek(f, 50, SEEK_SET); fputc(0x5A, f); fclose(f);
  ck(CtDerrLoad(bat, b, r) == -1 && !r[31], "arquivo estragado não vale");
  snprintf(inv, sizeof inv, "%s.invalido", path);
  ck(CtDerrStore(bat, b, y) && !stat(inv, &st) && CtDerrLoad(bat, b, r) == 1, "o estragado fica guardado, o novo funciona");
  uint8_t id[32] = { 1 };
  { uint8_t* big = calloc(1, 16 + CT_DERR_MAX * CT_DERR_REC); size_t len = 16 + CT_DERR_MAX * CT_DERR_REC;   // full
    memcpy(big, "TRSDERR1", 8); big[9] = CT_DERR_MAX >> 8;
    for (int i = 0; i < CT_DERR_MAX; i++) { uint8_t* q = big + 12 + i * CT_DERR_REC; q[0] = 1; q[1] = (uint8_t)i; q[2] = (uint8_t)(i >> 8); q[32] = 1; }
    uint32_t crc = CtTeHistoryCRC(big, len - 4); for (int i = 0; i < 4; i++) big[len - 4 + i] = (uint8_t)(crc >> (8 * i));
    f = fopen(path, "wb"); fwrite(big, 1, len, f); fclose(f); free(big); }
  ck(CtDerrLoad(bat, id, r) == 1 && CtDerrStore(bat, a, x) && CtDerrLoad(bat, a, r) == 1 && CtDerrLoad(bat, id, r) == 0, "cheio: sai o mais antigo");
  id[1] = 1; ck(CtDerrLoad(bat, id, r) == 1, "cheio: os outros ficam");
  unlink(path); ck(!symlink(inv, path) && CtDerrLoad(bat, b, r) == -1, "não segue atalho");
  printf("ct_derrotados: %d ok, %d falhas\n", ok, bad);
  return bad != 0;
}
