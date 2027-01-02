#ifndef CT_MEMORIA_H
#define CT_MEMORIA_H
/* Mapa da memória do motor (docs/PAINEL_DE_RECURSOS.md): cada bloco vivo de malloc/calloc/realloc/strdup, com a pilha de quem
 * o reservou. O ligador troca as chamadas (--wrap, motor/CMakeLists.txt): nenhum arquivo do motor precisa saber disto, e
 * desligado custa um teste por chamada.
 *   modo 1 (CtMemLiga(0)): conta o que for reservado daqui em diante; serve para achar o que só cresce.
 *   modo 2 (CT_MEMORIA=1, desde o começo): também põe uma guarda no fim de cada bloco (escrita fora), suja o que foi
 *   liberado (uso depois do free) e o segura um tempo antes de devolver (até 64 MB), para reconhecer free repetido, ponteiro
 *   solto e escrita depois do free. Mais lento: só para desenvolver. */
int CtMemLiga(int guardas);         /* 0 = esta build não tem (MSVC, macOS) */
/* Volta a custar um teste por chamada, e esquece o mapa. Só vale para o modo 1: as guardas do modo 2 foram pedidas para a partida inteira. */
void CtMemDesliga(void);
int CtMemModo(void);                /* 0 desligado, 1 conta, 2 com guardas */
void CtMemMarca(void);              /* "desde a marca" passa a ser desde agora */
int CtMemConfere(void);             /* confere as guardas dos blocos vivos e a sujeira dos soltos; devolve quantos estão estragados */
/* O mapa em texto TRSMEM1 (libere com free). varre: segue os ponteiros a partir das globais e da pilha deste fio e diz que
 * blocos ninguém alcança e que ponteiros apontam para bloco já solto; para o jogo enquanto isso. */
char* CtMemTexto(int* tamanho, int varre);
void CtMemAmbiente(void);           /* CT_MEMORIA=1 liga o modo 2; CT_MEMORIA_SAIDA=ARQUIVO grava o mapa ao sair */
#endif
