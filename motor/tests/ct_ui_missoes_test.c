// ct_ui_missoes_test.c -- 1.1.1, data-free proof of the Y menu's Missões tab (motor/src/ct_ui_missoes.h):
//  * the host's request TRS_UI_MISSOES counts only with the Abalone interface on (TRS_UI_ABALONE=1);
//  * the cursor over the seven tabs: one full turn to the right visits Equipar, Itens, Técnicas, Ajustes, Grupo, Missões,
//    Salvar in that order and returns to the start; the same to the left in reverse;
//  * Missões is a position of the CURSOR, never a value of the ROM's option ($0411): Grupo -> Missões -> Grupo and
//    Salvar -> Missões -> Salvar never move the ROM's option; Grupo -> Missões -> Salvar and back move it by exactly the
//    ROM's own 4 <-> 5 step; the ROM's option is always 0..5 and, on the tab, always 4 or 5;
//  * the bar's index <-> ROM option map is its own inverse (controle: a wrong table fails).
// Synthetic only; no game data.
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 TRS_UI_MISSOES=1 ./teste ligado
//   TRS_EMBEDDED=1 TRS_UI_ABALONE=1 ./teste pedido_nao         (the host did not ask: six tabs)
//   TRS_EMBEDDED=1 TRS_UI_MISSOES=1 ./teste sem_abalone        (no Abalone interface: nothing at all)
// Build: cc -std=gnu11 -O2 -I motor/src motor/tests/ct_ui_missoes_test.c -lm -o teste
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

const char* CtTextoSistema(const char* chave, const char* fallback) { (void)chave; return fallback; }
int CtTextoJogoAtivo(void) { return 0; }
const char* CtTextoJogo(int cat, int id) { (void)cat; (void)id; return NULL; }
const char* CtTextoJogoTrocarCat(const char* utf8, int cat) { (void)utf8; (void)cat; return NULL; }

#include "../src/ct_ui.c"
#include "../src/ct_ui_missoes.h"

static int g_ok, g_falhas;
static void ck(int cond, const char* what) {
  if (cond) { g_ok++; printf("OK    %s\n", what); }
  else { g_falhas++; printf("FALHA %s\n", what); }
}

typedef struct { int opt, miss; } Cur;
// What field.c does with one L/R press: the cursor's state from CtMissoesPasso and the ROM's own mover (wraps 0..5).
static void aperta(Cur* c, int dir) {
  int novo = 0, rom = CtMissoesPasso(c->opt, c->miss, dir, &novo);
  c->miss = novo;
  if (rom) c->opt = (c->opt + rom + 6) % 6;
}
static int aba(const Cur* c) { return CtMissoesIndice(c->opt, c->miss); }

int main(int argc, char** argv) {
  const char* modo = argc > 1 ? argv[1] : "";
  if (!strcmp(modo, "ligado")) ck(CtUiMissoesAba() == 1, "o pedido do motor (TRS_UI_MISSOES) vale com a interface Abalone");
  else if (!strcmp(modo, "pedido_nao")) ck(CtUiMissoesAba() == 0, "sem o pedido, nada muda: seis abas (controle negativo)");
  else if (!strcmp(modo, "sem_abalone")) ck(CtUiMissoesAba() == 0, "sem a interface Abalone o pedido não conta (controle negativo)");
  else { printf("modo desconhecido\n"); return 2; }
  if (strcmp(modo, "ligado")) { printf("\n%d verificações, %d falhas\n", g_ok, g_falhas); return g_falhas ? 1 : 0; }

  // uma volta inteira para a direita a partir de cada opção da ROM: 7 passos, as sete abas em ordem, de volta ao começo
  int voltaOk = 1, voltaEsqOk = 1, romOk = 1;
  for (int ini = 0; ini < 6; ini++) {
    Cur c = { ini, 0 }; int a0 = aba(&c), esperado = a0;
    for (int k = 0; k < 7; k++) {
      aperta(&c, +1); esperado = (esperado + 1) % 7;
      if (aba(&c) != esperado) voltaOk = 0;
      if (c.opt < 0 || c.opt > 5 || (c.miss && c.opt != 4 && c.opt != 5)) romOk = 0;
    }
    if (aba(&c) != a0 || c.opt != ini || c.miss) voltaOk = 0;
    c = (Cur){ ini, 0 }; esperado = a0;
    for (int k = 0; k < 7; k++) {
      aperta(&c, -1); esperado = (esperado + 6) % 7;
      if (aba(&c) != esperado) voltaEsqOk = 0;
      if (c.opt < 0 || c.opt > 5 || (c.miss && c.opt != 4 && c.opt != 5)) romOk = 0;
    }
    if (aba(&c) != a0 || c.opt != ini || c.miss) voltaEsqOk = 0;
  }
  ck(voltaOk, "sete passos para a direita: as sete abas em ordem e de volta ao começo (de cada opção)");
  ck(voltaEsqOk, "sete passos para a esquerda: as sete abas em ordem inversa e de volta ao começo");
  ck(romOk, "a opção da ROM fica sempre em 0..5 e, em Missões, em 4 ou 5");

  Cur c = { 4, 0 };                                    // Grupo
  aperta(&c, +1); ck(aba(&c) == CT_MISSOES_TAB && c.opt == 4 && c.miss, "Grupo -> direita = Missões, opção da ROM ainda 4");
  aperta(&c, -1); ck(aba(&c) == 4 && c.opt == 4 && !c.miss, "Missões -> esquerda = Grupo, opção da ROM ainda 4 (nada se mexeu)");
  c = (Cur){ 5, 0 };                                   // Salvar
  aperta(&c, -1); ck(aba(&c) == CT_MISSOES_TAB && c.opt == 5 && c.miss, "Salvar -> esquerda = Missões, opção da ROM ainda 5");
  aperta(&c, +1); ck(aba(&c) == 6 && c.opt == 5 && !c.miss, "Missões -> direita = Salvar, opção da ROM ainda 5");
  c = (Cur){ 4, 0 }; aperta(&c, +1); aperta(&c, +1);
  ck(aba(&c) == 6 && c.opt == 5 && !c.miss, "Grupo -> Missões -> Salvar: um passo da ROM (4 -> 5)");
  c = (Cur){ 5, 0 }; aperta(&c, -1); aperta(&c, -1);
  ck(aba(&c) == 4 && c.opt == 4 && !c.miss, "Salvar -> Missões -> Grupo: um passo da ROM (5 -> 4)");
  // o passo da ROM só existe ao atravessar Missões; ao entrar ou sair para o mesmo lado não há
  int n0 = 0, n1 = 0, nov;
  n0 += CtMissoesPasso(4, 0, +1, &nov) != 0; n0 += CtMissoesPasso(5, 0, -1, &nov) != 0;
  n1 += CtMissoesPasso(4, 1, -1, &nov) != 0; n1 += CtMissoesPasso(5, 1, +1, &nov) != 0;
  ck(n0 == 0 && n1 == 0, "entrar em Missões e voltar pelo mesmo lado não pede passo da ROM");
  ck(CtMissoesPasso(2, 0, +1, &nov) == +1 && nov == 0 && CtMissoesPasso(0, 0, -1, &nov) == -1 && nov == 0,
     "fora da vizinhança de Missões o passo é o original (Técnicas -> Ajustes, Equipar -> volta)");

  int mapa = 1;
  for (int a = 0; a < CT_MISSOES_N; a++) {
    int o = CtMissoesOpcao(a);
    if (a == CT_MISSOES_TAB) { if (o != -1) mapa = 0; }
    else if (o < 0 || o > 5 || CtMissoesIndice(o, 0) != a) mapa = 0;
  }
  ck(mapa && CtMissoesIndice(4, 1) == CT_MISSOES_TAB && CtMissoesIndice(5, 1) == CT_MISSOES_TAB, "índice da barra <-> opção da ROM: um é o inverso do outro");
  ck(CT_MISSOES_N == 7 && CT_MISSOES_TAB == 5, "sete abas, Missões é a 6ª (entre Grupo e Salvar)");

  printf("\n%d verificações, %d falhas\n", g_ok, g_falhas);
  return g_falhas ? 1 : 0;
}
