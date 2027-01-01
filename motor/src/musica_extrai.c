// musica_extrai.c -- The Rainbow Shell, ferramenta de desenvolvimento: cada música pedida, do começo, por N segundos, para
// dois WAV (32.040 Hz, estéreo, PCM16) numa pasta: musica_NN_chip.wav (a saída do chip, a de sempre) e, com a orquestra
// (CT_ORQUESTRA, sound/orquestra.h), musica_NN_orquestra.wav (a segunda saída, instrumentos trocados por gravações).
// Liga com CT_MUSICA_EXTRAI=PASTA CT_MUSICA_IDS=2A,0C [CT_MUSICA_SEGUNDOS=60]. Só lê o chip: o jogo não muda.
#include "musica_extrai.h"
#include "sound/external_playback.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SR 32040
#define POR_QUADRO 534

static void put16(FILE* f, unsigned v) { fputc((int)(v & 0xFF), f); fputc((int)((v >> 8) & 0xFF), f); }
static void put32(FILE* f, unsigned long v) { put16(f, (unsigned)(v & 0xFFFF)); put16(f, (unsigned)(v >> 16)); }
static int gravaWav(const char* path, const int16_t* pcm, long frames) {
  FILE* f = fopen(path, "wb");
  if (!f) return 0;
  unsigned long bytes = (unsigned long)frames * 4u;
  fwrite("RIFF", 1, 4, f); put32(f, 36 + bytes); fwrite("WAVEfmt ", 1, 8, f);
  put32(f, 16); put16(f, 1); put16(f, 2); put32(f, SR); put32(f, SR * 4u); put16(f, 4); put16(f, 16);
  fwrite("data", 1, 4, f); put32(f, bytes);
  for (long i = 0; i < frames * 2; i++) put16(f, (unsigned)(uint16_t)pcm[i]);
  int ok = !ferror(f);
  return fclose(f) == 0 && ok;
}
static void quadros(CtAudio* a, int n) {
  int16_t lixo[POR_QUADRO * 2];
  for (int i = 0; i < n; i++) { CtAudioFrame(a); CtAudioSamples(a, lixo, POR_QUADRO); }
}

int CtMusicaExtrai(CtAudio* a, uint8_t* mem7E, const char* pasta, CtOrquestra* orq) {
  if (!a || !mem7E || !pasta || !*pasta || !CtAudioReady(a)) { fprintf(stderr, "musica-extrai: chip de som indisponível\n"); return 0; }
  const char* ids = getenv("CT_MUSICA_IDS");
  if (!ids || !*ids) { fprintf(stderr, "musica-extrai: diga as músicas em CT_MUSICA_IDS (hex, ex. 2A,0C)\n"); return 0; }
  int seg = getenv("CT_MUSICA_SEGUNDOS") ? atoi(getenv("CT_MUSICA_SEGUNDOS")) : 60;
  if (seg < 1 || seg > 600) seg = 60;
  if (orq && !CtOrquestraAttach(orq, a)) { fprintf(stderr, "musica-extrai: a orquestra não ligou\n"); return 0; }
  CtPlayback* pb = NULL;   // mod de músicas inteiras (sound/trilha.h): a segunda saída toca com elas
  if (!orq && CtPlaybackTrilha(&pb, getenv("CT_MODS_DIR"), getenv("CT_ORQ_MOD")) && !CtPlaybackAttach(pb, a)) return 0;
  const int dois = orq || pb;
  long nq = (long)seg * 60;
  int16_t* chip = malloc((size_t)nq * POR_QUADRO * 2 * sizeof *chip);
  int16_t* alt = malloc((size_t)nq * POR_QUADRO * 2 * sizeof *alt);
  if (!chip || !alt) { free(chip); free(alt); return 0; }
  int feitas = 0;
  for (const char* p = ids; *p; ) {
    char* q; unsigned long id = strtoul(p, &q, 16);
    if (q == p || id > 0xFE) break;
    p = (*q == ',') ? q + 1 : q;
    mem7E[0x1E01] = 0x00; mem7E[0x1E02] = 0xFF; mem7E[0x1E03] = 0xFF; mem7E[0x1E00] = 0x81; CtAudioService(a, mem7E);   // para e prepara (C0/1B6E)
    quadros(a, 30);
    mem7E[0x1E01] = (uint8_t)id; mem7E[0x1E00] = 0x10; CtAudioService(a, mem7E);                                       // carrega e toca (C0/1B86)
    long n = 0; int pico = 0, picoAlt = 0;
    for (long k = 0; k < nq; k++) {
      CtAudioFrame(a);
      CtAudioSamplesPair(a, chip + n * 2, alt + n * 2, POR_QUADRO);
      for (int i = 0; i < POR_QUADRO * 2; i++) {
        int x = abs(chip[n * 2 + i]), y = abs(alt[n * 2 + i]);
        if (x > pico) pico = x;
        if (y > picoAlt) picoAlt = y;
      }
      n += POR_QUADRO;
    }
    char path[1200];
    snprintf(path, sizeof path, "%s/musica_%02lX_chip.wav", pasta, id);
    if (!gravaWav(path, chip, n)) { fprintf(stderr, "musica-extrai: falhou %s\n", path); continue; }
    if (dois) {
      snprintf(path, sizeof path, "%s/musica_%02lX_orquestra.wav", pasta, id);
      if (!gravaWav(path, alt, n)) { fprintf(stderr, "musica-extrai: falhou %s\n", path); continue; }
    }
    long dif = 0; for (long i = 0; i < n * 2; i++) if (chip[i] != alt[i]) dif++;
    fprintf(stderr, "musica-extrai: %02lX %d s pico chip %d, segunda saída %d, amostras diferentes %ld\n", id, seg, pico, picoAlt, dif);
    feitas++;
  }
  free(chip); free(alt);
  fflush(stdout);
  return feitas > 0;
}
