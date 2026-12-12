// efeitos_extrai.h -- ferramenta de desenvolvimento do The Rainbow Shell: cada efeito sonoro do jogo para um WAV
// (CT_EFEITOS_EXTRAI=PASTA). Ver efeitos_extrai.c e scripts/efeitos_extrair.sh.
#ifndef CT_EFEITOS_EXTRAI_H
#define CT_EFEITOS_EXTRAI_H
#include <stdint.h>
#include "audio.h"
// Toca cada efeito dos dois conjuntos (campo e batalha) e grava PASTA/campo_NN.wav, PASTA/batalha_NN.wav e
// PASTA/efeitos.tsv. mem7E = a página de WRAM do jogo (a caixa de correio $1E00). Devolve 1 se gravou algum.
int CtEfeitosExtrai(CtAudio* a, uint8_t* mem7E, const char* pasta);
#endif
