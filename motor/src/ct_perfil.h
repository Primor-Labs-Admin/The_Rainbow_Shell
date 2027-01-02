#ifndef CT_PERFIL_H
#define CT_PERFIL_H
/* Perfil por amostras (docs/PAINEL_DE_RECURSOS.md): cerca de mil vezes por segundo, anota a pilha de chamadas do fio
 * principal. Diz em que FUNÇÃO o tempo vai e quem a chamou; não conta chamadas. Parado, não custa nada.
 * Windows x64: outro fio suspende o principal e lê a pilha pelas tabelas de exceção (não precisa de símbolos).
 * Linux: um relógio interrompe o próprio fio principal. Outros sistemas: CtPerfilLiga devolve 0. */
int CtPerfilLiga(double segundos);        /* chame no fio a medir; <= 0 = até CtPerfilTexto. 0 = não deu (ou já ligado) */
int CtPerfilEstado(void);                 /* 0 parado, 1 gravando, 2 pronto para CtPerfilTexto */
char* CtPerfilTexto(int* tamanho);        /* para, devolve o texto (free) e volta a 0 */
void CtPerfilEspera(int sim);             /* o fio está só esperando a hora do próximo quadro: vai para "espera" */
/* Ao vivo: depois de CtPerfilLiga(0), cada CtPerfilPede entrega a `escreve` o que se juntou desde o pedido anterior. Nada disso
 * roda no fio medido: quem amostra troca de árvore e um fio de fundo monta o texto e chama `escreve`. */
void CtPerfilVivo(void (*escreve)(const char* texto, int tamanho));
void CtPerfilPede(void);
void CtPerfilPara(void);                  /* desliga e joga fora o que houver */
int CtPerfilFundo(void (*tarefa)(void));  /* uma tarefa no mesmo fio de fundo; 0 = ele ainda está com a anterior */
void CtPerfilAmbiente(void);              /* CT_PERFIL=ARQUIVO: grava a execução inteira e escreve o arquivo na saída */
#endif
