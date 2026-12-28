#ifndef CT_ACAO_H
#define CT_ACAO_H
#include <stdint.h>
/* Combate de ação (opcional; docs/COMBATE_ACAO.md). TRS_LUTA_ACAO=1 liga; vazio = a luta do cartucho, sem nenhum desvio.
 * Aqui ficam só as regras do combo, sem o motor: quantos golpes, a pausa, o dano de cada um e o tempo que ele custa. */
enum {
  CT_ACAO_GOLPES = 3,           /* golpes de um combo inteiro */
  CT_ACAO_DANO_PCT = 30,        /* cada golpe, em % do ataque comum: o combo vale 90% */
  CT_ACAO_TEMPO_PCT = 40,       /* ...e o tempo que ele custa, em % da barra de quem ataca */
  CT_ACAO_PAUSA = 90,           /* quadros de espera depois do combo inteiro (1,5 s) */
  CT_ACAO_PAUSA_CURTA = 30,     /* ...e depois de um combo interrompido */
  CT_ACAO_MEMORIA = 24          /* um toque no botão vale por estes quadros (durante o golpe, até ele acabar) */
};
typedef struct {
  int n;                        /* golpes já dados neste combo (0 = nenhum) */
  int segue;                    /* o golpe atual emenda no próximo: o personagem fica perto do inimigo */
  int pausa, pedido, antes;     /* quadros de espera, validade do toque, botão no quadro anterior */
} CtAcao;
/* Um quadro. `golpe` = um golpe do combo está em cena. A pausa corre também durante a ação dos outros. */
static inline void CtAcaoQuadro(CtAcao* a, int botao, int golpe) {
  if (botao && !a->antes) a->pedido = CT_ACAO_MEMORIA;
  else if (botao && a->pedido < 2) a->pedido = 2;          /* segurar repete */
  else if (a->pedido > 0 && !golpe) a->pedido--;
  a->antes = botao;
  if (!golpe && a->pausa > 0) a->pausa--;
}
static inline int CtAcaoPronto(const CtAcao* a) { return a->segue || (a->pausa == 0 && a->pedido > 0); }
static inline void CtAcaoAbre(CtAcao* a) { a->n++; a->segue = 0; a->pedido = 0; }
/* No fim do golpe, antes da volta: emenda? `resta` = ainda haverá inimigo de pé. */
static inline int CtAcaoEmenda(CtAcao* a, int resta) {
  if (a->segue) return 1;
  a->segue = resta && a->n < CT_ACAO_GOLPES && a->pedido > 0;
  return a->segue;
}
static inline void CtAcaoFecha(CtAcao* a) {
  if (a->segue) return;
  a->pausa = a->n >= CT_ACAO_GOLPES ? CT_ACAO_PAUSA : CT_ACAO_PAUSA_CURTA;
  a->n = 0;
}
static inline int CtAcaoDano(int dano) {                    /* 0 = errou; um acerto tira ao menos 1 */
  if (dano <= 1) return dano;
  int d = (dano * CT_ACAO_DANO_PCT + 50) / 100;
  return d < 1 ? 1 : d;
}
/* O relógio da luta para durante um golpe. Para o combo não render mais ataques por turno do inimigo, cada golpe adianta
 * as barras de todos: CT_ACAO_TEMPO_PCT da barra de quem ataca (`recarga`). */
static inline int CtAcaoTempo(int recarga) { return recarga * CT_ACAO_TEMPO_PCT / 100; }
/* O golpe em paralelo: dado enquanto a ação de outro está em cena. É uma camada da imagem; o motor recebe só o dano,
 * quando essa ação fecha. Posições em 1/16 de ponto. */
enum { CT_ACAO_PARADO, CT_ACAO_VAI, CT_ACAO_CORTA, CT_ACAO_VOLTA };
enum {
  CT_ACAO_PASSO = 4 * 16,       /* pontos por quadro na ida e na volta */
  CT_ACAO_PASSO_FUGA = 9 * 16,  /* ...na volta às pressas: alguém mirou nele, ou é a vez da técnica dele */
  CT_ACAO_PERTO = 24 * 16,      /* a que distância do inimigo ele para */
  CT_ACAO_IMPACTO = 15          /* quadro do corte em que o golpe acerta */
};
typedef struct {
  int fase, t, x, y, casaX, casaY, pressa;
  int alvo, anim, cur, dwell, pose, face, clarao;
  int dano, tipo, critico;      /* o golpe já sorteado; tipo 3 = dano, 1 = cura, 5 = errou */
  int pend[11], limpa[11], tempo;   /* o que espera a ação fechar: dano, estados que o golpe tira, tempo das barras */
} CtAcaoCamada;
static inline int CtAcaoRaiz(int v) { int r = 0; while ((r + 1) * (r + 1) <= v) r++; return r; }
/* Anda até `falta` de (gx,gy); 1 = chegou. */
static inline int CtAcaoAnda(CtAcaoCamada* c, int gx, int gy, int falta, int passo) {
  int dx = gx - c->x, dy = gy - c->y, d = CtAcaoRaiz(dx * dx + dy * dy), anda = d - falta;
  if (anda <= 0) return 1;
  if (anda > passo) anda = passo;
  c->x += dx * anda / d; c->y += dy * anda / d;
  return d - falta <= passo;
}
#endif
