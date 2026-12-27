// ct_nomes_en_test.c -- tabela só de nomes em inglês (CT_NOMES_EN): carrega sem ligar o modo PT.
//   ct_nomes_en_test TABELA   (TRSTXT/1, ex.: idioma_textos_jogo/textos_en.txt do pacote Idioma)
// Sai 0 quando tudo confere. Não usa nenhum dado do jogo. Para compilar sozinho, ligue texto_jogo.c com quatro funções vazias:
// CtUiDecodeMenuCode, CtUiDecodeVwfCode, CtRomByte e CtRomViewHas (só o mapa de texto do jogo as usa).
#include "texto_jogo.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_falhas;
#define CONFERE(cond, ...) do { if (!(cond)) { g_falhas++; printf("FALHA %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

int main(int argc, char** argv) {
  if (argc < 2) { fprintf(stderr, "uso: %s TABELA\n", argv[0]); return 2; }
  setenv("CT_NOMES_EN", argv[1], 1);
  unsetenv("CT_TEXTO_JOGO");
  CtTextoJogoCarregar();
  CONFERE(!CtTextoJogoAtivo(), "o modo PT não pode ligar com a tabela em inglês");
  CONFERE(CtTextoJogoNomesEn(), "a tabela em inglês deveria estar carregada");
  CONFERE(CtTextoJogoTroca(), "a troca de texto deveria estar ligada");
  const struct { int id; const char* nome; } k[] = {
    { 5, "Thunderstorm" }, { 49, "Thunderstorm" }, { 14, "Glacier Fall" }, { 50, "Glacier Fall" }, { 22, "Firestorm" },
    { 51, "Firestorm" }, { 38, "Deluge" }, { 15, "Great Cure" }, { 39, "Great Cure" }, { 33, "Healing Tongue" },
    { 34, "Tongue Slash" }, { 40, "Toad Drop" }, { 30, "Gatling Punch" }, { 42, "Rolling Kick" } };
  for (size_t i = 0; i < sizeof k / sizeof *k; i++) {
    const char* t = CtTextoJogo(CT_TXT_TECNICA, k[i].id);
    CONFERE(t && !strcmp(t, k[i].nome), "técnica %d: esperava \"%s\", veio \"%s\"", k[i].id, k[i].nome, t ? t : "(nada)");
  }
  CONFERE(CtTextoJogoContagem(CT_TXT_TECNICA) == (int)(sizeof k / sizeof *k), "a tabela deveria ter só %zu nomes (tem %d)", sizeof k / sizeof *k, CtTextoJogoContagem(CT_TXT_TECNICA));
  CONFERE(CtTextoJogo(CT_TXT_TECNICA, 4) == NULL, "técnica 4 não está na tabela em inglês");
  CONFERE(CtTextoJogo(CT_TXT_ITEM, 14) == NULL, "itens não estão na tabela em inglês");
  printf(g_falhas ? "%d FALHA(S)\n" : "ok: tabela em inglês confere\n", g_falhas);
  return g_falhas ? 1 : 0;
}
