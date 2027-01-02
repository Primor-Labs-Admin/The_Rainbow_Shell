#ifndef CT_RECURSOS_H
#define CT_RECURSOS_H
/* Painel de recursos (F3 no Abalone, docs/PAINEL_DE_RECURSOS.md): onde o motor gasta o tempo de cada quadro, e o
 * processador e a memória de um processo. Só mede: nada aqui muda a simulação, a imagem ou o som.
 *
 * As partes não se somam duas vezes: abrir uma parte dentro de outra para o relógio da de fora. Só o fio principal
 * abre e fecha partes. O que não está em nenhuma delas é a LOGICA (regras do jogo e composição da tela). */
#include <stdint.h>
enum { CT_REC_LOGICA, CT_REC_MAPA, CT_REC_IMAGEM, CT_REC_25D, CT_REC_MUNDO, CT_REC_SALAS, CT_REC_SOM, CT_REC_VOZES, CT_REC_ENTREGA, CT_REC_N };
void CtRecIni(int parte);
void CtRecFim(void);
/* O trabalho do quadro acabou (antes da espera pelo relógio) / o próximo começa (depois dela). Com um pedido do
 * Abalone (o marcador "recursos-quer" na pasta da sessão), grava "recursos" uma vez por segundo.
 * Enquanto houver o marcador "perfil-vivo", o perfil por funções (ct_perfil.h) fica ligado e sai em "perfil" a cada segundo. */
void CtRecQuadroFim(int pulado);
void CtRecQuadroIni(void);
void CtRecCena(int cena);   /* a cena do jogo que está na tela (-1: nenhuma) */
/* Contas puras, para o teste: `agora` em ms. */
#define CT_REC_PARADA_MS 250.0   /* quadro mais longo que isto é pausa ou carga: fica fora das médias e conta em "paradas" */
#define CT_REC_LISTA 128
typedef struct { double ms[CT_REC_N], antes[CT_REC_N], nopior[CT_REC_N], desde, trab, pior, trabIni; int pilha[8], n, aberto; unsigned quadros, pulados, paradas, hist[64]; uint16_t lista[CT_REC_LISTA]; } CtRecConta;   /* lista: cada quadro, em décimos de ms */
void CtRecContaIni(CtRecConta* c, int parte, double agora);
void CtRecContaFim(CtRecConta* c, double agora);
void CtRecContaQuadroIni(CtRecConta* c, double agora);
void CtRecContaQuadroFim(CtRecConta* c, double agora, int pulado);
int CtRecContaTexto(const CtRecConta* c, double janelaMs, char* out, int max);
/* Processador (ms de usuário e de núcleo do sistema, somados os fios) e memória física (bytes). 0 = não deu. */
int CtRecProcesso(long pid, double* usuarioMs, double* sistemaMs, uint64_t* memoria);
/* --recursos-de PID: uma linha por segundo "usuario_ms sistema_ms memoria relogio_ms" até o processo PID acabar ou
 * ninguém mais ler. O Abalone não tem como perguntar isso ao Windows; o motor pergunta por ele. */
int CtRecVigia(const char* pid);
#endif
