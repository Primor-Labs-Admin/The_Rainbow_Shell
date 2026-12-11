// ct_mods.h -- a ponte de mods do The Rainbow Shell no motor nativo (etapa B4, docs/MODS_MOTOR.md).
//
// Um mod é uma pasta mods/<id>/ com:
//   mod.json     as opções do mod; cada opção traz só os BYTES NOVOS ("patches": endereço SNES, passo, hash dos bytes
//                originais e bytes novos). É o mesmo arquivo que o motor emulado (Godot) já lê.
//   sombra.json  o cadastro do modo sombra: o que o mod muda de propósito (docs/MODO_SOMBRA.md seção 7).
//
// No motor nativo não existe ROM em execução: os dados vêm do ct_assets.dat que a primeira execução montou da ROM do
// jogador (pasta dele, nunca o repositório). As tabelas da ROM ficam lá como entradas CT_ASSET_TABLE, lidas pelo
// romview (src/romview.h) com o mesmo endereço da ROM. A ponte aplica as trocas do mod NESSAS tabelas, em memória,
// depois de conferir o hash dos bytes originais; o arquivo ct_assets.dat nunca muda.
//
// Recusa (nada da opção é aplicado, o jogo segue sem ela): mod.json ilegível, opção inexistente, rom_sha1 de outra
// ROM, byte fora das tabelas que o motor lê (o motor nativo não veria a troca), hash original diferente, dois mods no
// mesmo byte, opção que pede ajuste de núcleo ("core") que o motor nativo ainda não tem.
//
// Ligar: CT_MODS="id=opcao,id=opcao" e CT_MODS_DIR=<pasta com as pastas dos mods> (padrão: mods). Sem CT_MODS, nada
// acontece (Modo Original: idêntico ao motor sem a ponte). CT_MODS_LOG=<arquivo> grava o resumo (uma linha por mod).
#pragma once
#include <stdint.h>

// Aplica os mods pedidos em CT_MODS sobre as tabelas do romview (chamar depois de CtRomViewUse). Devolve quantos
// mods foram aplicados; os recusados aparecem em stderr e no CT_MODS_LOG como "RECUSADO".
int CtModsApply(void);
// Caminho 2: troca, no contêiner recém-lido (malloc), as entradas que as diferenças <id>=<opcao>.ctmd dos mods
// pedidos mudam (pasta CT_MODS_DADOS, padrão "mods" ao lado do ct_assets.dat). Chamado por CtAssetsOpen e pelo
// CtDataPackLoad. Devolve quantas diferenças entraram; sem CT_MODS não faz nada.
// Retorno negativo: recusa estrita da montagem; chamador deve cancelar a abertura dos dados.
int CtModsOverlay(uint8_t** data, long* len, const char* path);
// Quantas leituras o jogo fez de bytes trocados por mods até agora (prova de que o motor leu a troca).
long CtModsReads(void);
// Grava a linha final de leituras no CT_MODS_LOG (chamado na saída do jogo).
void CtModsFinish(void);
// SHA-256 de `n` bytes em hex minúsculo (65 bytes com o zero final).
void CtModsSha256Hex(const uint8_t* p, long n, char out[65]);

// Diagnostic-only ordered loader transcript; incomplete for external media.
int CtModsTraceDigest(uint8_t out[32]);
