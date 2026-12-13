// orquestra.c -- The Rainbow Shell: instrumentos do chip trocados por gravações (orquestra.h).
#include "orquestra.h"
#include "ct_path_abs.h"
#include "../ct_mod_selection.h"
#include "external_pcm.h"
#include "mixer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define MAX_INSTR 128
#define MAX_AMOSTRAS 32
#define LIMITE_OITAVAS 1.0                      // quanto uma gravação pode ser esticada (acima disso, a nota usa o chip)
#define CABECA 18                               // dois blocos BRR: o começo da amostra na RAM de som

typedef struct Gravacao { int16_t* pcm; uint32_t n, lacoIni, lacoFim; double periodo; double ganho; } Gravacao;
typedef struct Instr {
  int id; int troca; double periodo; double ganho;
  uint8_t cabeca[CABECA]; int temCabeca;
  int nGrav; Gravacao g[MAX_AMOSTRAS];
} Instr;
typedef struct Canal { const Instr* in; const Gravacao* g; double pos; int mudo; } Canal;
struct CtOrquestra {
  Instr in[MAX_INSTR]; int nInstr, nTroca;
  Canal ch[8];
  uint16_t cacheAdr[8]; int cacheIdx[8]; int cacheN;   // endereços já reconhecidos (validados pelo conteúdo)
  int log;
  int solo, soloChip;   // (diagnóstico) CT_ORQ_SOLO=XX: só o instrumento XX soa; CT_ORQ_SOLO_CHIP=1: e com a amostra do chip
};

static int regular(const char* p, long max) { struct stat s; return !lstat(p, &s) && S_ISREG(s.st_mode) && s.st_size > 0 && s.st_size <= max; }
static int pasta(const char* p) { struct stat s; return !lstat(p, &s) && S_ISDIR(s.st_mode); }
static int hex2(const char* s, int* out) {
  if (strlen(s) != 2) return 0;
  int v = 0;
  for (int i = 0; i < 2; i++) { char c = s[i]; int n = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; if (n < 0) return 0; v = v * 16 + n; }
  *out = v; return 1;
}
static int nomeSimples(const char* s) {               // só letras, números, _ - . e terminado em .wav
  size_t n = strlen(s);
  if (n < 5 || n > 80 || strcmp(s + n - 4, ".wav")) return 0;
  for (size_t i = 0; i < n; i++) { char c = s[i]; if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.')) return 0; }
  return s[0] != '.';
}
static Instr* acha(CtOrquestra* o, int id) { for (int i = 0; i < o->nInstr; i++) if (o->in[i].id == id) return &o->in[i]; return NULL; }

static int carregaWav(const char* path, Gravacao* g) {
  if (!regular(path, 32L * 1024 * 1024)) return 0;
  FILE* f = fopen(path, "rb"); if (!f) return 0;
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  uint8_t* b = malloc((size_t)n); if (!b) { fclose(f); return 0; }
  int ok = fread(b, 1, (size_t)n, f) == (size_t)n; fclose(f);
  CtExternalPcm p = {0};
  if (ok) ok = CtExternalPcmWav(b, (size_t)n, &p);
  free(b);
  if (!ok) return 0;
  g->pcm = malloc(p.frames * sizeof *g->pcm);
  if (!g->pcm) { CtExternalPcmFree(&p); return 0; }
  for (size_t i = 0; i < p.frames; i++) g->pcm[i] = p.samples[i * 2];
  g->n = (uint32_t)p.frames;
  CtExternalPcmFree(&p);
  return 1;
}

void CtOrquestraFree(CtOrquestra* o) {
  if (!o) return;
  for (int i = 0; i < o->nInstr; i++) for (int k = 0; k < o->in[i].nGrav; k++) free(o->in[i].g[k].pcm);
  free(o);
}
int CtOrquestraInstrumentos(const CtOrquestra* o) { return o ? o->nTroca : 0; }

CtOrquestra* CtOrquestraLoad(const char* dir, const CtAudio* a) {
  if (!dir || !*dir || strlen(dir) > 800 || !a) return NULL;
  char path[1200];
  snprintf(path, sizeof path, "%s/orquestra.txt", dir);
  if (!regular(path, 65536)) { fprintf(stderr, "[orquestra] sem %s\n", path); return NULL; }
  FILE* f = fopen(path, "rb"); if (!f) return NULL;
  CtOrquestra* o = calloc(1, sizeof *o); if (!o) { fclose(f); return NULL; }
  o->log = getenv("CT_ORQ_LOG") != NULL;
  o->solo = getenv("CT_ORQ_SOLO") ? (int)strtol(getenv("CT_ORQ_SOLO"), NULL, 16) : 0;
  o->soloChip = getenv("CT_ORQ_SOLO_CHIP") != NULL;
  // todos os instrumentos do jogo ficam conhecidos pela cabeça (para reconhecer e para o registro); trocados só os do mapa
  int total = CtAudioInstrumentCount(a);
  for (int id = 1; id <= total && o->nInstr < MAX_INSTR; id++) {
    int len = 0; const uint8_t* blk = CtAudioSampleBlock(a, id, &len);
    Instr* in = &o->in[o->nInstr++]; in->id = id;
    if (blk && len >= CABECA) { memcpy(in->cabeca, blk, CABECA); in->temCabeca = 1; }
  }
  char line[300]; int ok = 1, linha = 0;
  if (!fgets(line, sizeof line, f) || strcmp(line, "TRSORQ/1\n")) ok = 0;
  while (ok && fgets(line, sizeof line, f)) {
    linha++;
    if (line[0] == '#' || line[0] == '\n') continue;
    char kind[4], ids[8], a1[96], a2[32], a3[32], a4[32], a5[32];
    int nf = sscanf(line, "%3s %7s %95s %31s %31s %31s %31s", kind, ids, a1, a2, a3, a4, a5);
    int id; if (nf < 2 || !hex2(ids, &id)) { ok = 0; break; }
    Instr* in = acha(o, id);
    if (!in || !in->temCabeca) { ok = 0; break; }
    if (!strcmp(kind, "I") && nf == 4) {
      in->periodo = atof(a1) / 1000.0; in->ganho = atof(a2) / 100.0;
      if (in->periodo < 1.0 || in->periodo > 20000.0 || in->ganho <= 0 || in->ganho > 4) { ok = 0; break; }
      if (!in->troca) { in->troca = 1; o->nTroca++; }
    } else if (!strcmp(kind, "S") && nf == 7 && nomeSimples(a1) && in->nGrav < MAX_AMOSTRAS) {
      Gravacao* g = &in->g[in->nGrav];
      snprintf(path, sizeof path, "%s/%s", dir, a1);
      if (!carregaWav(path, g)) { fprintf(stderr, "[orquestra] arquivo ruim: %s\n", a1); ok = 0; break; }
      g->periodo = atof(a2) / 1000.0; g->lacoIni = (uint32_t)strtoul(a3, NULL, 10); g->lacoFim = (uint32_t)strtoul(a4, NULL, 10);
      g->ganho = atof(a5) / 100.0;
      if (g->periodo < 1.0 || g->lacoIni > g->lacoFim || g->lacoFim > g->n || (g->lacoFim && g->lacoFim - g->lacoIni < 16) || g->ganho <= 0 || g->ganho > 8) {
        free(g->pcm); g->pcm = NULL; ok = 0; break; }
      in->nGrav++;
    } else { ok = 0; break; }
  }
  fclose(f);
  for (int i = 0; ok && i < o->nInstr; i++) if (o->in[i].troca && !o->in[i].nGrav) ok = 0;
  if (!ok || !o->nTroca) { fprintf(stderr, "[orquestra] mapa inválido (linha %d); som original\n", linha); CtOrquestraFree(o); return NULL; }
  fprintf(stderr, "[orquestra] %d instrumentos trocados por gravações (%s)\n", o->nTroca, dir);
  return o;
}

CtOrquestra* CtOrquestraLoadMod(const char* root, const char* sel, const CtAudio* a) {
  if (!sel || !*sel || !a) return NULL;
  if (!root || !CT_PATH_IS_ABS(root) || strlen(root) > 800 || !CtModSelectionValid(sel) || strchr(sel, ',')) {
    fprintf(stderr, "[orquestra] seleção recusada; som original\n"); return NULL; }
  const char* eq = strchr(sel, '='); if (!eq) return NULL;
  char dir[1024]; int n = snprintf(dir, sizeof dir, "%s/%.*s", root, (int)(eq - sel), sel);
  if (n < 0 || n >= (int)sizeof dir - 16 || !pasta(root) || !pasta(dir)) { fprintf(stderr, "[orquestra] mod não instalado; som original\n"); return NULL; }
  strcat(dir, "/orquestra");
  if (!pasta(dir)) { fprintf(stderr, "[orquestra] mod sem a pasta orquestra; som original\n"); return NULL; }
  return CtOrquestraLoad(dir, a);
}

// O instrumento que a nota toca: o começo da amostra na RAM de som comparado às cabeças conhecidas.
static const Instr* reconhece(CtOrquestra* o, const uint8_t* aram, uint16_t adr) {
  if ((unsigned)adr + CABECA > 0x10000u) return NULL;
  const uint8_t* p = aram + adr;
  for (int k = 0; k < o->cacheN; k++)
    if (o->cacheAdr[k] == adr) { const Instr* in = &o->in[o->cacheIdx[k]]; if (!memcmp(in->cabeca, p, CABECA)) return in; break; }
  for (int i = 0; i < o->nInstr; i++)
    if (o->in[i].temCabeca && !memcmp(o->in[i].cabeca, p, CABECA)) {
      int k = o->cacheN < 8 ? o->cacheN++ : (int)(adr % 8);
      o->cacheAdr[k] = adr; o->cacheIdx[k] = i;
      return &o->in[i];
    }
  return NULL;
}

static double passo(const Instr* in, const Gravacao* g, int pitch) { return (pitch / 4096.0) * g->periodo / in->periodo; }

static int voz(void* ctx, int ch, const uint8_t* aram, int keyon, uint16_t sampleAdr, int pitchReg, int pitch, int* raw) {
  CtOrquestra* o = ctx; Canal* c = &o->ch[ch & 7];
  if (keyon) {
    c->in = NULL; c->g = NULL; c->pos = 0;
    const Instr* in = reconhece(o, aram, sampleAdr);
    if (in && in->troca) {
      const Gravacao* best = NULL; double bd = 1e9;
      for (int k = 0; k < in->nGrav; k++) {
        double st = passo(in, &in->g[k], pitchReg > 0 ? pitchReg : 0x1000);
        double d = fabs(log2(st));
        if (d < bd) { bd = d; best = &in->g[k]; }
      }
      if (bd > LIMITE_OITAVAS) best = NULL;   // esticar mais de uma oitava deforma a gravação: essa nota fica com o chip
      c->in = in; c->g = best;
    }
    c->mudo = o->solo && (!in || in->id != o->solo);
    if (o->solo && o->soloChip && !c->mudo) c->g = NULL;
    if (o->log) fprintf(stderr, "orq ch=%d adr=%04X instr=%02X P=%04X %s semitons=%+.1f\n", ch, sampleAdr, in ? in->id : 0, pitchReg,
                        c->g ? "gravacao" : "chip", c->g ? 12.0 * log2(passo(c->in, c->g, pitchReg)) : 0.0);
  }
  if (c->mudo) { *raw = 0; return 1; }
  if (!c->g) return 0;
  const Gravacao* g = c->g;
  // Hermite de 4 pontos sobre a gravação
  double pos = c->pos;
  uint32_t i = (uint32_t)pos; double t = pos - i;
  int32_t s[4];
  for (int k = 0; k < 4; k++) {
    int64_t j = (int64_t)i - 1 + k;
    if (g->lacoFim && j >= (int64_t)g->lacoFim) j = g->lacoIni + (j - g->lacoFim) % (g->lacoFim - g->lacoIni);
    s[k] = (j >= 0 && j < (int64_t)g->n) ? g->pcm[j] : 0;
  }
  double c0 = s[1], c1 = 0.5 * (s[2] - s[0]), c2 = s[0] - 2.5 * s[1] + 2.0 * s[2] - 0.5 * s[3], c3 = 0.5 * (s[3] - s[0]) + 1.5 * (s[1] - s[2]);
  double v = ((c3 * t + c2) * t + c1) * t + c0;
  v *= g->ganho * c->in->ganho;
  *raw = v > 131071 ? 131071 : v < -131072 ? -131072 : (int)v;   // o mixer aplica o envelope antes de limitar a 16 bits
  // avança como o chip avança (P, dobrado pelo PMON, 0 enquanto começa)
  c->pos += passo(c->in, g, pitch);
  if (g->lacoFim) { while (c->pos >= g->lacoFim) c->pos -= (g->lacoFim - g->lacoIni); }
  else if (c->pos >= g->n) c->pos = g->n;
  return 1;
}

int CtOrquestraAttach(CtOrquestra* o, CtAudio* a) {
  if (!o || !a) return 0;
  if (!CtAudioExternalActive(a) && !CtAudioExternalBegin(a, NULL, NULL, NULL)) return 0;
  memset(o->ch, 0, sizeof o->ch);
  return CtAudioExternalVoz(a, voz, o);
}
