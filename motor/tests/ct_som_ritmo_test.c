// ct_som_ritmo_test.c -- as regras de ct_som_ritmo.h num relógio simulado: o laço do motor (som, desenho, ritmo de 60 Hz,
// âncora nova acima de 250 ms) contra um aparelho que tira 1024 amostras por vez. Sem som, sem jogo.
//   cc -std=c11 -Wall -I motor/src motor/tests/ct_som_ritmo_test.c -lm -o t && ./t
#include "ct_som_ritmo.h"
#include <stdio.h>
#include <stdlib.h>
#define T (1000.0 / 60)
#define SPF 800
typedef struct { int vazios, vaziosFim, seguidos, desenhos, folga; } Res;
static unsigned semente;
static double acaso(void) { semente = semente * 1103515245u + 12345u; return ((semente >> 16) & 32767) / 32767.0; }
// novo = 0: a regra de antes (folga fixa de 3, no máximo 1 imagem pulada). Um minuto.
static Res roda(int novo, double desenho, double varia, double pico, int cada) {
  CtSomRitmo r = { novo ? CT_SOM_FOLGA_INI : 3, !novo, 0 }; Res o = { 0 }; semente = 7;
  double agora = 0, ancora = 0, fila = 0, tira = 0; long n = 0, re = 0; double custo = 0; int pula = 0, seg = 0, run = 0, tocou = 0;
  for (int q = 0; q < 3600; q++) {
    while (tira <= agora) { if (tocou) fila = fila > 1024 ? fila - 1024 : 0; tira += 1024 / 48.0; }
    const int baixo = novo && tocou && CtSomBaixo(&r, fila, SPF, custo);
    if (fila <= CtSomTeto(&r) * SPF) { if (fila == 0) { if (tocou) { o.vazios++; if (q >= 1800) o.vaziosFim++; CtSomSecou(&r, re); } fila += r.folga * SPF; } fila += SPF; tocou = 1; }
    agora += 2.5;                                                   // (a lógica e o som)
    if (!pula) { const double t0 = agora - 2.5; agora += desenho + varia * acaso() + (cada && q % cada == cada - 1 ? pico : 0); o.desenhos++; run = 0; custo = CtSomCusto(custo, (agora - t0) / T); } else if (++run > o.seguidos) o.seguidos = run;
    n++; const double prazo = ancora + n * T, tarde = agora - prazo;
    if (tarde < 0) { agora = prazo; pula = CtSomPula(0, baixo, 1, &seg); continue; }
    if (tarde > 250) { ancora += tarde; re++; pula = 0; continue; }
    pula = CtSomPula(tarde >= T, baixo, 1, &seg);
  }
  o.folga = r.folga; return o;
}
static int falhas;
static void ck(int ok, const char* m) { if (!ok) { falhas++; printf("FALHOU: %s\n", m); } }
int main(void) {
  static const struct { const char* nome; double d, v, p; int c; } C[] = {
    { "leve (2D)", 4, 2, 0, 0 }, { "casa do Crono, 14 a 18 ms", 14, 4, 0, 0 }, { "mapa, 17 a 23 ms", 17, 6, 0, 0 },
    { "mapa com picos de 60 ms", 17, 6, 40, 90 }, { "PC fraco, 35 a 45 ms", 35, 10, 0, 0 }, { "PC muito fraco, 55 a 65 ms", 55, 10, 0, 0 } };
  for (unsigned i = 0; i < sizeof C / sizeof *C; i++) {
    const Res a = roda(0, C[i].d, C[i].v, C[i].p, C[i].c), b = roda(1, C[i].d, C[i].v, C[i].p, C[i].c);
    printf("%-28s buracos no som por minuto: antes %4d, agora %3d (na segunda metade %d); imagens/s: antes %2d, agora %2d; folga %d\n",
           C[i].nome, a.vazios, b.vazios, b.vaziosFim, a.desenhos / 60, b.desenhos / 60, b.folga);
    ck(b.vazios <= a.vazios, "nunca mais buracos do que antes"); ck(b.vaziosFim == 0, "depois de se ajustar, nenhum buraco");
    ck(b.seguidos <= CT_SOM_PULA_MAX, "a imagem nunca para"); if (!i) ck(b.desenhos == 3600 && b.folga == CT_SOM_FOLGA_INI, "PC folgado: nada muda");
  }
  ck(roda(0, 35, 10, 0, 0).vazios > 0, "controle: a regra antiga falha no PC fraco");
  CtSomRitmo r = { CT_SOM_FOLGA_INI, 0, 0 }; ck(CtSomSecou(&r, 1) == CT_SOM_FOLGA_INI, "uma parada longa não aumenta a folga");
  for (int i = 0; i < 20; i++) CtSomSecou(&r, 1);
  ck(r.folga == CT_SOM_FOLGA_MAX, "a folga tem teto");
  CtSomRitmo f = { 0, 1, 0 }; CtSomSecou(&f, 0); ck(!f.folga && !CtSomBaixo(&f, 0, SPF, 9) && CtSomTeto(&f) == 6, "CT_SOM_FOLGA=0: o comportamento antigo");
  ck(CtSomEscolha(NULL) == -1 && CtSomEscolha("") == -1 && CtSomEscolha("auto") == -1 && CtSomEscolha("4") == -1 && CtSomEscolha("12") == -1 && !CtSomEscolha("0") && CtSomEscolha("3") == 3, "escolha: só 0 a 3");
  for (int e = 0; e <= CT_PULAR_MAX; e++) { int seg = 0, des = 0; for (int i = 0; i < 1200; i++) des += !CtSomPulaCom(e, 0, 0, 1, &seg); ck(des == 1200 / (e + 1), "escolha: 60, 30, 20 e 15 imagens por segundo"); }
  for (int e = 0; e <= CT_PULAR_MAX; e++) { int seg = 0, run = 0, pior = 0; for (int i = 0; i < 1200; i++) { run = CtSomPulaCom(e, 1, 1, 1, &seg) ? run + 1 : 0; if (run > pior) pior = run; }
    ck(pior == (e ? CT_SOM_PULA_MAX : 0), "sempre atrasado: nunca mais que o teto; desligado não pula"); }
  { int a = 0, b = 0, igual = 1; for (int i = 0; i < 500; i++) { const int t = i % 7 < 4, x = i % 5 == 0; igual &= CtSomPula(t, x, 1, &a) == CtSomPulaCom(-1, t, x, 1, &b); } ck(igual, "automático: igual à regra"); }
  printf(falhas ? "%d falhas\n" : "ok\n", falhas); return falhas != 0;
}
