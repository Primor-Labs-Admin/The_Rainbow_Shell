// orquestra.h -- The Rainbow Shell: instrumentos do chip trocados por gravações (orquestra com instrumentos livres).
// Cada voz da música continua a do jogo (as notas, os volumes, o envelope, o eco e o pan que o driver dá); só o timbre
// vem de uma gravação no lugar da amostra BRR. Mexe só na segunda saída (a mistura sombra, mixer.h CtMixerSombra.voz):
// a saída do chip fica igual, amostra por amostra.
//
// Pasta com orquestra.txt e os WAV (PCM16, 32.040 Hz, mono ou estéreo; usa o canal esquerdo):
//   TRSORQ/1
//   I <instr hex> <periodo nativo em milesimos de amostra> <ganho %>         o instrumento do jogo (1-based, $C7:0AEA)
//   S <instr hex> <arquivo.wav> <periodo em milesimos> <laco_ini> <laco_fim> <ganho %>   uma gravação (até 32 por instr)
// laco_ini = laco_fim = 0: toca uma vez. Na nota, a gravação de tom mais próximo é escolhida.
#ifndef CT_ORQUESTRA_H
#define CT_ORQUESTRA_H
#include <stdint.h>
#include "../audio.h"

typedef struct CtOrquestra CtOrquestra;
CtOrquestra* CtOrquestraLoad(const char* dir, const CtAudio* a);   // NULL se a pasta não serve (nada muda)
// Pelo mod instalado (CT_ORQ_MOD="id=opção", raiz CT_MODS_DIR): a pasta é <raiz>/<id>/orquestra. Mesmas regras do
// pacote de áudio (CtPlaybackLoad): seleção válida, uma só, raiz absoluta, pastas de verdade (não links). NULL: som original.
CtOrquestra* CtOrquestraLoadMod(const char* root, const char* sel, const CtAudio* a);
void CtOrquestraFree(CtOrquestra* o);
int  CtOrquestraAttach(CtOrquestra* o, CtAudio* a);                // liga na mistura sombra (abre uma se preciso)
int  CtOrquestraInstrumentos(const CtOrquestra* o);                // quantos instrumentos troca
#endif
