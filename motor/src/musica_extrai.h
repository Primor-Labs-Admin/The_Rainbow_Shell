// musica_extrai.h -- ferramenta de desenvolvimento do The Rainbow Shell: toca músicas do jogo num chip de som e grava a
// saída do chip e a segunda saída (a mistura sombra, com a orquestra quando há) em WAV. Ver musica_extrai.c.
#ifndef CT_MUSICA_EXTRAI_H
#define CT_MUSICA_EXTRAI_H
#include <stdint.h>
#include "audio.h"
#include "sound/orquestra.h"
int CtMusicaExtrai(CtAudio* a, uint8_t* mem7E, const char* pasta, CtOrquestra* orq);
#endif
