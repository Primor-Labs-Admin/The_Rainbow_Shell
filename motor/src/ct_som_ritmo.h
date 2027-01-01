// ct_som_ritmo.h -- The Rainbow Shell: como o ritmo do jogo protege o som.
// O som sai do mesmo laço que desenha a imagem: um desenho caro (uma sala ou o mapa da Dobra Viva) atrasa o próximo
// bloco de som, e a fila do aparelho seca (o engasgo). Duas regras, sem tocar na lógica do jogo:
//  - com a fila baixa (menos som do que um desenho leva, mais um quadro), a imagem cede: até CT_SOM_PULA_MAX quadros seguidos sem desenho, em vez de HOST_MAX_SKIPS;
//  - cada vez que a fila seca por atraso do desenho, a reserva de silêncio cresce um quadro, até CT_SOM_FOLGA_MAX.
#ifndef CT_SOM_RITMO_H
#define CT_SOM_RITMO_H
enum { CT_SOM_FOLGA_INI = 4, CT_SOM_FOLGA_MAX = 8, CT_SOM_PULA_MAX = 5, CT_SOM_BAIXO = 2 };   // (em quadros de 1/60 s)
typedef struct { int folga, fixa; long reancoras; } CtSomRitmo;   // fixa: CT_SOM_FOLGA escolhida por quem roda
// A fila secou durante o jogo. Uma parada longa (carga, janela arrastada: uma nova âncora) não diz nada do desenho.
static inline int CtSomSecou(CtSomRitmo* r, long reancoras) {
  const int parada = reancoras != r->reancoras; r->reancoras = reancoras;
  if (!r->fixa && r->folga && !parada && r->folga < CT_SOM_FOLGA_MAX) r->folga++;
  return r->folga;
}
// desenho: quantos quadros de 1/60 s um quadro desenhado tem levado (CtSomCusto).
static inline int CtSomBaixo(const CtSomRitmo* r, double naFila, int porQuadro, double desenho) {
  const double min = desenho + 1 > CT_SOM_BAIXO ? desenho + 1 : CT_SOM_BAIXO; return r->folga && naFila < porQuadro * min; }
static inline double CtSomCusto(double custo, double agora) { return agora > custo ? agora : custo + (agora - custo) * .05; }   // (sobe na hora, desce devagar)
static inline int CtSomTeto(const CtSomRitmo* r) { return !r->folga ? 6 : r->folga + 6 > 12 ? r->folga + 6 : 12; }   // (quadros na fila: acima, o bloco é descartado)
// Um quadro inteiro atrasado: o próximo desenho é pulado? *seguidos = quantos já foram.
static inline int CtSomPula(int atrasado, int baixo, int normal, int* seguidos) {
  if (!atrasado) { *seguidos = 0; return 0; }
  if (++*seguidos > (baixo ? CT_SOM_PULA_MAX : normal)) { *seguidos = 0; return 0; }
  return 1;
}
// A escolha do jogador (CT_PULAR_QUADROS): -1 automático (a regra acima), 0 nunca pula, N desenha 1 imagem a cada N + 1.
// Com N, um PC que nem assim alcança ainda pula mais pela regra automática. O tempo do jogo nunca muda.
enum { CT_PULAR_MAX = 3 };
static inline int CtSomEscolha(const char* e) { return e && e[0] >= '0' && e[0] <= '0' + CT_PULAR_MAX && !e[1] ? e[0] - '0' : -1; }
static inline int CtSomPulaCom(int escolha, int atrasado, int baixo, int normal, int* seguidos) {
  if (escolha < 0) return CtSomPula(atrasado, baixo, normal, seguidos);
  if (!escolha) { *seguidos = 0; return 0; }
  if (*seguidos < escolha) { ++*seguidos; return 1; }
  return CtSomPula(atrasado, baixo, normal > escolha ? normal : escolha, seguidos);
}
#endif
