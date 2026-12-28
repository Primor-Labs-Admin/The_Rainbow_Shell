#ifndef CT_ACAO_H
#define CT_ACAO_H
#include <stdint.h>
/* Combate de ação (opcional; docs/COMBATE_ACAO.md). TRS_LUTA_ACAO=1 liga; vazio = a luta do cartucho, sem nenhum desvio.
 * Aqui ficam só as regras do combo, sem o motor: quantos golpes, a pausa, o dano de cada um e o tempo que ele custa. */
enum {
  CT_ACAO_GOLPES = 3,           /* golpes de um combo inteiro */
  CT_ACAO_DANO_PCT = 40,        /* cada golpe, em % do ataque comum: o combo vale 120% */
  CT_ACAO_PAUSA = 90,           /* quadros de espera depois do combo inteiro (1,5 s) */
  CT_ACAO_PAUSA_CURTA = 30,     /* ...e depois de um combo interrompido */
  CT_ACAO_MEMORIA = 24          /* um toque no botão vale por estes quadros (durante o golpe, até ele acabar) */
};
typedef struct {
  int n;                        /* golpes já dados neste combo (0 = nenhum) */
  int segue;                    /* o golpe atual emenda no próximo: o personagem fica perto do inimigo */
  int pausa, pedido, antes;     /* quadros de espera, validade do toque, botão no quadro anterior */
} CtAcao;
/* Um quadro. `golpe` = um golpe do combo está em cena; `parado` = outra ação está em cena (o tempo da luta não corre). */
static inline void CtAcaoQuadro(CtAcao* a, int botao, int golpe, int parado) {
  if (botao && !a->antes) a->pedido = CT_ACAO_MEMORIA;
  else if (botao && a->pedido < 2) a->pedido = 2;          /* segurar repete */
  else if (a->pedido > 0 && !golpe) a->pedido--;
  a->antes = botao;
  if (!golpe && !parado && a->pausa > 0) a->pausa--;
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
 * as barras de todos: a parte dele num ataque comum (`recarga` = a barra de quem ataca), menos a pausa que já corre. */
static inline int CtAcaoTempo(int recarga) {
  int t = recarga * CT_ACAO_DANO_PCT / 100 - CT_ACAO_PAUSA / 2 / CT_ACAO_GOLPES;
  return t > 0 ? t : 0;
}
#endif
