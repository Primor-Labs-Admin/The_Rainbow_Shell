// ct_som_recente.h -- The Rainbow Shell: os últimos segundos do som do jogo, para anexar a um chamado.
// Fica só na memória. Com CT_SOM_RECENTE=1 (o launcher liga), cada pausa grava um WAV na pasta da sessão, apagada ao fim.
#ifndef CT_SOM_RECENTE_H
#define CT_SOM_RECENTE_H
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
enum { CT_SOM_RECENTE_SEG = 15 };
typedef struct { int16_t* anel; size_t cabe, pos, tem; int hz; } CtSomRecente;   // cabe, pos e tem em pares (esquerda, direita)
static inline int CtSomRecenteAbre(CtSomRecente* r, int hz) {
  memset(r, 0, sizeof *r); if (hz < 8000 || hz > 96000) return 0;
  r->anel = (int16_t*)malloc((size_t)hz * CT_SOM_RECENTE_SEG * 4); if (!r->anel) return 0;
  r->cabe = (size_t)hz * CT_SOM_RECENTE_SEG; r->hz = hz; return 1;
}
static inline void CtSomRecentePoe(CtSomRecente* r, const int16_t* pares, size_t n) {
  if (!r->anel || !pares) return;
  if (n > r->cabe) { pares += (n - r->cabe) * 2; n = r->cabe; }
  const size_t a = n < r->cabe - r->pos ? n : r->cabe - r->pos;
  memcpy(r->anel + r->pos * 2, pares, a * 4); memcpy(r->anel, pares + a * 2, (n - a) * 4);
  r->pos = (r->pos + n) % r->cabe; r->tem = r->tem + n > r->cabe ? r->cabe : r->tem + n;
}
// Cabeçalho WAV (44 bytes) e as duas partes do anel, da mais antiga para a mais nova. 0 = nada gravado ainda.
static inline int CtSomRecenteWav(const CtSomRecente* r, uint8_t cab[44], const void** a, size_t* an, const void** b, size_t* bn) {
  if (!r->anel || !r->tem) return 0;
  const size_t ini = (r->pos + r->cabe - r->tem) % r->cabe, p = r->tem < r->cabe - ini ? r->tem : r->cabe - ini;
  *a = r->anel + ini * 2; *an = p * 4; *b = r->anel; *bn = (r->tem - p) * 4;
  const uint32_t d = (uint32_t)(r->tem * 4), v[11] = { 0x46464952u, 36 + d, 0x45564157u, 0x20746d66u, 16, 1u | 2u << 16, (uint32_t)r->hz, (uint32_t)r->hz * 4, 4u | 16u << 16, 0x61746164u, d };
  for (int i = 0; i < 11; i++) for (int k = 0; k < 4; k++) cab[i * 4 + k] = (uint8_t)(v[i] >> (k * 8));
  return 1;
}
static inline void CtSomRecenteFecha(CtSomRecente* r) { free(r->anel); memset(r, 0, sizeof *r); }
#endif
