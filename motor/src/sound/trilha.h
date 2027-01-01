// trilha.h -- The Rainbow Shell: músicas inteiras em MP3 no lugar das do chip (pasta orquestra/ do mod, orquestra.txt).
#ifndef CT_TRILHA_H
#define CT_TRILHA_H
#include <stdint.h>
typedef struct CtTrilha CtTrilha;
// Mapa "TRSTRILHA/1"; posições em amostras do MP3 decodificado (tocadas a 32.040 Hz):
//   M ID ganho inicio fim [laco]              arquivo ID.mp3
//   D ID ANTES ganho inicio fim [laco]        arquivo ID_ANTES.mp3, quando a música tocada antes foi ANTES
// Sem laco a música toca uma vez. NULL se a pasta não tem um mapa deste tipo (*outro = 1) ou se ele é inválido.
CtTrilha* CtTrilhaLoad(const char* dir, int* outro);
void CtTrilhaFree(CtTrilha* t);
void CtTrilhaZera(CtTrilha* t);                     // recomeça a acompanhar o chip
// Uma amostra: antes da mistura (diz se cala a música do chip) e depois dela (soma a música em sum).
int CtTrilhaAntes(CtTrilha* t, const uint8_t* ram);
void CtTrilhaDepois(CtTrilha* t, const uint8_t* ram, int volume, int sum[2]);
#endif
