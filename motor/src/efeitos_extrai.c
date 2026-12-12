// efeitos_extrai.c -- The Rainbow Shell, ferramenta de desenvolvimento: toca cada efeito sonoro do jogo sozinho, num chip
// de som recém-ligado, e grava um WAV por efeito (32.040 Hz, estéreo, PCM16) numa pasta do jogador. Liga com
// CT_EFEITOS_EXTRAI=PASTA (scripts/efeitos_extrair.sh). Só lê o chip: nada do jogo muda, e nada sai da pasta pedida.
// Conjuntos: campo (set A, o do chip ao ligar) e batalha (set B, comando $70 01). Nomes campo_NN.wav / batalha_NN.wav,
// NN = o número do comando $18 em hexadecimal (o mesmo do pacote de áudio TRSAUDIO/1, linhas F/B).
// CT_EFEITOS_IDS=4F,40,... limita aos números dados (os dois conjuntos); CT_EFEITOS_CONJUNTO=campo|batalha limita o conjunto.
#include "efeitos_extrai.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SR 32040
#define POR_QUADRO 534
#define MAX_QUADROS (60 * 12)          // um efeito que não para (vento, máquina) é cortado em 12 s
#define SILENCIO_FIM (SR * 6 / 10)     // 0,6 s seguidos sem som depois do começo = acabou
#define LIMIAR 6                       // |amostra| <= 6 conta como silêncio (o chip em repouso dá 0)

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

static int idPedido(const char* lista, unsigned id) {
  if (!lista || !*lista) return 1;
  const char* p = lista;
  while (*p) {
    char* q; unsigned long v = strtoul(p, &q, 16);
    if (q == p) return 0;
    if (v == id) return 1;
    p = (*q == ',') ? q + 1 : q;
  }
  return 0;
}

static void quadros(CtAudio* a, int n, int16_t* lixo) {
  for (int i = 0; i < n; i++) { CtAudioFrame(a); CtAudioSamples(a, lixo, POR_QUADRO); }
}

int CtEfeitosExtrai(CtAudio* a, uint8_t* mem7E, const char* pasta) {
  if (!a || !mem7E || !pasta || !*pasta || !CtAudioReady(a)) { fprintf(stderr, "efeitos-extrai: chip de som indisponível\n"); return 0; }
  const char* ids = getenv("CT_EFEITOS_IDS");
  const char* so = getenv("CT_EFEITOS_CONJUNTO");
  char tsvPath[1200]; snprintf(tsvPath, sizeof tsvPath, "%s/efeitos.tsv", pasta);
  FILE* tsv = fopen(tsvPath, "w");
  if (!tsv) { fprintf(stderr, "efeitos-extrai: não deu para escrever em %s\n", pasta); return 0; }
  fprintf(tsv, "arquivo\tnumero\tsegundos\tpico\tobservacao\n");
  int16_t* pcm = malloc((size_t)MAX_QUADROS * POR_QUADRO * 2 * sizeof(int16_t));
  int16_t lixo[POR_QUADRO * 2];
  if (!pcm) { fclose(tsv); return 0; }
  int comSom = 0, vazios = 0;
  { const char* mus = getenv("CT_EFEITOS_MUSICA");   // (diagnóstico) toca uma música 3 s e diz o pico
    if (mus && *mus) { mem7E[0x1E01] = (uint8_t)strtoul(mus, NULL, 16); mem7E[0x1E00] = 0x10; CtAudioService(a, mem7E);
      int pk = 0; for (int q = 0; q < 180; q++) { CtAudioFrame(a); CtAudioSamples(a, lixo, POR_QUADRO);
        for (int i = 0; i < POR_QUADRO * 2; i++) if (abs(lixo[i]) > pk) pk = abs(lixo[i]); }
      fprintf(stdout, "efeitos-extrai: musica %s pico %d\n", mus, pk); } }
  // Silencia a música (o boot do campo pode ter posto uma): comando $81 com fade instantâneo, depois espera.
  mem7E[0x1E01] = 0x00; mem7E[0x1E02] = 0xFF; mem7E[0x1E03] = 0xFF; mem7E[0x1E00] = 0x81; CtAudioService(a, mem7E);
  quadros(a, 30, lixo);
  for (int conj = 0; conj < 2; conj++) {
    const char* nome = conj ? "batalha" : "campo";
    if (so && *so && strcmp(so, nome)) continue;
    mem7E[0x1E01] = (uint8_t)conj; mem7E[0x1E00] = 0x70; CtAudioService(a, mem7E);   // $70: o conjunto do modo
    quadros(a, 20, lixo);
    for (unsigned id = 0; id < 256; id++) {
      if (id == 0xFF || !idPedido(ids, id)) continue;
      mem7E[0x1E01] = 0xFF; mem7E[0x1E00] = 0x18; CtAudioService(a, mem7E);            // cala o par antes
      mem7E[0x1E01] = 0xFF; mem7E[0x1E00] = 0x19; CtAudioService(a, mem7E);
      quadros(a, 20, lixo);
      mem7E[0x1E01] = (uint8_t)id; mem7E[0x1E02] = 0x80; mem7E[0x1E00] = 0x18; CtAudioService(a, mem7E);
      long n = 0, ultimoSom = -1, primeiro = -1; int pico = 0;
      for (int q = 0; q < MAX_QUADROS; q++) {
        CtAudioFrame(a); CtAudioSamples(a, pcm + n * 2, POR_QUADRO);
        for (int i = 0; i < POR_QUADRO; i++) {
          int l = pcm[(n + i) * 2], r = pcm[(n + i) * 2 + 1];
          int m = abs(l) > abs(r) ? abs(l) : abs(r);
          if (m > pico) pico = m;
          if (m > LIMIAR) { ultimoSom = n + i; if (primeiro < 0) primeiro = n + i; }
        }
        n += POR_QUADRO;
        if (primeiro < 0 && n >= SR * 2) break;                                       // 2 s e nada: vazio
        if (primeiro >= 0 && n - ultimoSom > SILENCIO_FIM) break;
      }
      char path[1200]; snprintf(path, sizeof path, "%s/%s_%02X.wav", pasta, nome, id);
      if (primeiro < 0) { vazios++; fprintf(tsv, "-\t%02X\t0\t0\tvazio\n", id); continue; }
      long fim = ultimoSom + SR / 20; if (fim > n) fim = n;                            // 50 ms de cauda
      const char* obs = (n >= (long)MAX_QUADROS * POR_QUADRO) ? "cortado em 12 s (repete)" : "";
      if (!gravaWav(path, pcm + primeiro * 2, fim - primeiro)) { fprintf(stderr, "efeitos-extrai: falhou %s\n", path); continue; }
      comSom++;
      fprintf(tsv, "%s_%02X.wav\t%02X\t%.2f\t%d\t%s\n", nome, id, id, (double)(fim - primeiro) / SR, pico, obs);
    }
  }
  free(pcm);
  fclose(tsv);
  fprintf(stdout, "efeitos-extrai: %d com som, %d vazios, pasta %s\n", comSom, vazios, pasta);
  fflush(stdout);
  return comSom > 0;
}
