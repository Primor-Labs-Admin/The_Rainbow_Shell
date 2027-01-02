/* Contas do painel de recursos (src/ct_recursos.c), sem SDL e sem dados do jogo:
 *   cc -std=c11 -D_GNU_SOURCE -DCT_RECURSOS_SO_CONTAS -I motor/src motor/tests/ct_recursos_test.c motor/src/ct_recursos.c -lm -o t && ./t */
#include "ct_recursos.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <process.h>
#define PID _getpid()
#else
#include <unistd.h>
#define PID getpid()
#endif
static int falhas, feitos;
#define OK(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
static int perto(double a, double b) { return fabs(a - b) < 1e-9; }
int main(void) {
  CtRecConta c; memset(&c, 0, sizeof c); char b[4096];
  /* um quadro de 10 ms: 2 de lógica, 5 de imagem com 3 de salas dentro, 3 de som */
  CtRecContaQuadroIni(&c, 100);
  CtRecContaIni(&c, CT_REC_IMAGEM, 102); CtRecContaIni(&c, CT_REC_SALAS, 103); CtRecContaFim(&c, 106); CtRecContaFim(&c, 107);
  CtRecContaIni(&c, CT_REC_SOM, 107); CtRecContaFim(&c, 110);
  CtRecContaQuadroFim(&c, 110, 0);
  OK(perto(c.ms[CT_REC_LOGICA], 2)); OK(perto(c.ms[CT_REC_IMAGEM], 2)); OK(perto(c.ms[CT_REC_SALAS], 3)); OK(perto(c.ms[CT_REC_SOM], 3));
  OK(perto(c.trab, 10) && c.quadros == 1);
  OK(perto(c.nopior[CT_REC_SALAS], 3) && c.lista[0] == 100);
  /* a espera entre os quadros não conta */
  CtRecContaQuadroIni(&c, 116); CtRecContaQuadroFim(&c, 120, 1);
  OK(perto(c.ms[CT_REC_LOGICA], 6) && c.pulados == 1 && perto(c.trab, 14));
  double soma = 0; for (int i = 0; i < CT_REC_N; i++) soma += c.ms[i];
  OK(perto(soma, c.trab));
  /* uma pausa longa fica fora das médias, e as partes dela também */
  CtRecContaQuadroIni(&c, 130); CtRecContaIni(&c, CT_REC_MAPA, 131); CtRecContaFim(&c, 900); CtRecContaQuadroFim(&c, 1000, 0);
  OK(c.quadros == 2 && c.paradas == 1 && perto(c.ms[CT_REC_MAPA], 0) && perto(c.trab, 14) && perto(c.pior, 10));
  /* fora de um quadro nada conta; fechar a mais não quebra; fundo demais não estoura e volta ao começo */
  CtRecContaIni(&c, CT_REC_SOM, 1100); CtRecContaFim(&c, 1200); CtRecContaFim(&c, 1200); CtRecContaQuadroFim(&c, 1300, 0);
  OK(perto(c.ms[CT_REC_SOM], 3) && c.quadros == 2 && c.n == 0);
  for (int i = 0; i < 20; i++) CtRecContaIni(&c, CT_REC_MAPA, 1300);
  for (int i = 0; i < 20; i++) CtRecContaFim(&c, 1300);
  OK(c.n == 0);
  CtRecContaIni(&c, 99, 1300); OK(c.pilha[0] == CT_REC_LOGICA); CtRecContaFim(&c, 1300);
  /* o texto */
  int n = CtRecContaTexto(&c, 1000, b, (int)sizeof b);
  OK(n == (int)strlen(b) && !strncmp(b, "TRSREC1\n", 8));
  OK(strstr(b, "\nquadros 2\n") && strstr(b, "\npulados 1\n") && strstr(b, "\nparadas 1\n") && strstr(b, "\ntrabalho 7.000\n") && strstr(b, "\np99 11\n") && strstr(b, "\nparte.salas 1.500\n") && strstr(b, "\npior.salas 3.000\n") && strstr(b, "\nlista 100,40\n"));
  OK(perto(c.nopior[CT_REC_LOGICA], 2));     /* (o segundo quadro, menor, não troca o pior) */
  OK(CtRecContaTexto(&c, 1000, b, 40) == 0);
  memset(&c, 0, sizeof c); OK(CtRecContaTexto(&c, 1000, b, (int)sizeof b) > 0 && strstr(b, "\np99 0\n"));
  /* este processo; e um que não existe */
  double u = -1, s = -1; uint64_t m = 0;
#if defined(_WIN32) || defined(__linux__)
  OK(CtRecProcesso((long)PID, &u, &s, &m) && u >= 0 && s >= 0 && m > 100000);
#endif
  OK(!CtRecProcesso(2147483646L, &u, &s, &m));
  OK(CtRecVigia("abc") == 2 && CtRecVigia("-1") == 2 && CtRecVigia("") == 2 && CtRecVigia(NULL) == 2);
  printf("recursos: %d conferencias, %d falhas\n", feitos, falhas);
  return falhas != 0;
}
