// voz.h - The Rainbow Shell: vozes nos golpes da batalha (código do The Rainbow Shell, não do Belthasar original).
//
// O motor chama CtVozAcao na abertura de técnicas e CtVozImpacto no impacto físico confirmado: quem age (o personagem, não o
// lugar na fila) e o que faz (ataque, crítico ou o número da técnica, o mesmo índice da ROM em CC:15C4). A voz só lê;
// não escreve nada no estado do jogo, então com as vozes desligadas o jogo é o mesmo.
//
// Mapa externo explícito CT_VOZ_MAPA, texto tabulado, caminhos relativos à raiz explícita CT_VOZ_RAIZ. WAV e MP3.
// Sem mapa válido não há áudio adicional. O gerenciador externo seleciona os recursos; opção INI legada só tem efeito
// quando existe mapa válido e a variável CT_VOZES não foi definida.
// CT_VOZES=1 liga sem mexer no arquivo de opções. CT_VOZ_LOG=<arquivo> grava cada ação reconhecida (ligado ou não).
#ifndef CT_VOZ_H
#define CT_VOZ_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

void CtVozInit(int outHz);                    // lê o mapa (uma vez); outHz = a taxa da saída de som
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Partial identity: unresolved includes unread and failed rows; playing includes delayed voices. */
int CtVozEffectiveDigest(uint8_t out[32], unsigned* unresolved, unsigned* playing);
#endif
int  CtVozLigado(void);                       // a opção (ou CT_VOZES=1)
void CtVozOpcao(int ligado);                  // o field.c passa a opção do jogador (settings.h vozes)
// Uma ação de herói abriu. charId 0..6 (Crono..Magus); techId 0 = ataque físico, 1..116 = técnica (CC:15C4);
// crit = o ataque físico tirou crítico. frame = o quadro do motor (só para o registro).
void CtVozAcao(int frame, int charId, int techId, int crit);
// Ataque físico confirmado: primeiro áudio no impacto; intervalos relativos do mapa preservados.
void CtVozImpacto(int frame, int charId, int crit);
// Inimigo (id da ROM = byte 0 do bloco do combatente) fez algo: tipo 'a' = ataque comum, 'g' = técnica ou golpe forte,
// 'd' = levou dano. Só toca se o mapa tiver o personagem "inimigo" e o grupo do id (CtVozGrupoInimigo); só lê o jogo.
void CtVozInimigo(int frame, int enemyId, int tipo);
const char* CtVozGrupoInimigo(int enemyId);   // NULL = id sem som
// Reações do grupo: uma vez por quadro da luta, HP, HP máximo, personagem e se pode falar, por lugar (0..2). Só lê.
void CtVozGrupo(int frame, const int hp[3], const int max[3], const int quem[3], const int apto[3]);
void CtVozGolpe(int lugar, int valor);
void CtVozQuadro(int quadro);                 // o quadro do motor (registro de gravação e "há voz tocando?")
// Optional external phase: 1 actor animation, 2 target effect, 3..6 popup sets 0..3.
void CtVozFase(int frame, int charId, int techId, int fase);
// Soma as vozes que estão tocando em `buf` (estéreo intercalado, `frames` quadros de som), antes do volume.
void CtVozMix(int16_t* buf, int frames);
void CtVozMixGain(int16_t* buf, int frames, int gain);
// Conferência sem som: decodifica todos os arquivos do mapa e imprime quantos e quanto duram. Volta o nº de falhas.
int  CtVozConfere(void);
// Agenda sem som das técnicas de..ate: imprime início e fim (em amostras) de cada som que a ação põe na fila.
int  CtVozSequencia(int de, int ate);

#ifdef __cplusplus
}
#endif
#endif
