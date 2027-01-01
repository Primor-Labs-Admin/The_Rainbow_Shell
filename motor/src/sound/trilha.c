// trilha.c -- The Rainbow Shell: toca as músicas em MP3 lendo o arquivo aos poucos (nada inteiro na memória).
// Acompanha o driver do chip: começa quando ele monta as pistas, segue o volume e os fades dele, e quando ele retoma a
// música guardada (fim de uma luta) continua do ponto em que ela parou.
#include "ct_path_abs.h"
#include "trilha.h"
#include "../dr_mp3.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#define BUF 16384
#define MIN_BUF 6000          // sobra mínima para o decodificador ver um quadro e o cabeçalho do seguinte
#define SAIDA 640             // 20 ms de saída ao trocar ou parar
#define MAX_MP3 (64L * 1024 * 1024)
typedef struct Faixa { int tem; unsigned ganho; long ini, fim, laco; } Faixa;     // laco < 0: toca uma vez
typedef struct Extra { int id, antes; Faixa f; } Extra;
typedef struct Toca {
  FILE* f; const Faixa* fx; int id, acabou, vol;
  drmp3dec dec, decLaco; long arqLaco, posLaco; int temLaco;
  uint8_t buf[BUF]; int n, p; long arq;             // arq: posição no arquivo de buf[0]
  int16_t pcm[DRMP3_MAX_SAMPLES_PER_FRAME]; int q, i, canais; long pos;   // pos: amostra (do MP3) de pcm[i]
} Toca;
struct CtTrilha {
  char dir[1100]; Faixa m[255]; Extra ex[16]; int nEx;
  Toca* agora, *saindo, *salvo; uint8_t pistas[17]; int saida, song, espera, zero, cand, anterior, ligada, rampa; long tempo;
};
static int regular(const char* p, long max) { struct stat s; return !lstat(p, &s) && S_ISREG(s.st_mode) && s.st_size > 0 && s.st_size <= max; }
static void fecha(Toca** t) { if (*t) { if ((*t)->f) fclose((*t)->f); free(*t); *t = NULL; } }
static void enche(Toca* t) {
  if (t->n - t->p >= MIN_BUF) return;
  memmove(t->buf, t->buf + t->p, (size_t)(t->n - t->p)); t->arq += t->p; t->n -= t->p; t->p = 0;
  t->n += (int)fread(t->buf + t->n, 1, (size_t)(BUF - t->n), t->f);
}
static int quadro(Toca* t) {      // decodifica o próximo quadro; 0 no fim do arquivo
  for (int volta = 0; volta < 64; volta++) {
    enche(t);
    if (t->n - t->p < 4) return 0;
    const Faixa* fx = t->fx; drmp3dec antes; const int guarda = fx->laco >= 0 && !t->temLaco;
    if (guarda) antes = t->dec;
    const long arq = t->arq + t->p; drmp3dec_frame_info in;
    int k = drmp3dec_decode_frame(&t->dec, t->buf + t->p, t->n - t->p, t->pcm, &in);
    if (in.frame_bytes <= 0) return 0;
    t->p += in.frame_bytes;
    if (k <= 0) continue;                           // cabeçalho sem som (Xing, ID3)
    t->pos += t->q - t->i; t->q = k; t->i = 0; t->canais = in.channels;
    if (guarda && fx->laco < t->pos + k) { t->decLaco = antes; t->arqLaco = arq; t->posLaco = t->pos; t->temLaco = 1; }
    return 1;
  }
  return 0;
}
static int salta(Toca* t, long alvo) {
  while (t->pos + (t->q - t->i) <= alvo) if (!quadro(t)) return 0;
  t->i += (int)(alvo - t->pos); t->pos = alvo; return 1;
}
static Toca* abre(CtTrilha* t, int id, const Faixa* fx, int antes) {
  char path[1200];
  if (antes >= 0) snprintf(path, sizeof path, "%s/%02X_%02X.mp3", t->dir, id, antes); else snprintf(path, sizeof path, "%s/%02X.mp3", t->dir, id);
  Toca* o = calloc(1, sizeof *o); if (!o) return NULL;
  o->f = fopen(path, "rb"); o->fx = fx; o->id = id; drmp3dec_init(&o->dec);
  if (!o->f || !salta(o, fx->ini)) { fprintf(stderr, "[trilha] não consegui tocar %s\n", path); fecha(&o); return NULL; }
  return o;
}
static void amostra(Toca* o, int s[2]) {
  s[0] = s[1] = 0;
  if (o->acabou) return;
  if (o->pos >= o->fx->fim) {
    if (o->fx->laco < 0 || !o->temLaco || fseek(o->f, o->arqLaco, SEEK_SET)) { o->acabou = 1; return; }
    o->dec = o->decLaco; o->n = o->p = 0; o->arq = o->arqLaco; o->q = o->i = 0; o->pos = o->posLaco;
    if (!salta(o, o->fx->laco)) { o->acabou = 1; return; }
  } else if (o->i >= o->q && !quadro(o)) { o->acabou = 1; return; }
  s[0] = o->pcm[o->i * o->canais]; s[1] = o->pcm[o->i * o->canais + (o->canais > 1)];
  o->i++; o->pos++;
}
static int numero(const char* s, long max, long* out) {
  long v = 0; if (!*s) return 0;
  for (; *s; s++) { if (*s < '0' || *s > '9') return 0; v = v * 10 + (*s - '0'); if (v > max) return 0; }
  *out = v; return 1;
}
static int hexa(const char* s, int* out) {
  int v = 0; if (strlen(s) != 2) return 0;
  for (; *s; s++) { int n = *s >= '0' && *s <= '9' ? *s - '0' : *s >= 'A' && *s <= 'F' ? *s - 'A' + 10 : -1; if (n < 0) return 0; v = v * 16 + n; }
  *out = v; return v > 0 && v < 255;
}
static int faixa(Faixa* f, char c[][16], int n) {
  long g; if (n != 3 && n != 4) return 0;
  f->laco = -1;
  if (!numero(c[0], 400, &g) || !numero(c[1], 32040L * 60, &f->ini) || !numero(c[2], 32040L * 600, &f->fim) || f->fim < f->ini + 640) return 0;
  if (n == 4 && (!numero(c[3], f->fim - 640, &f->laco) || f->laco < f->ini)) return 0;
  f->ganho = (unsigned)g; f->tem = 1; return 1;
}
CtTrilha* CtTrilhaLoad(const char* dir, int* outro) {
  if (outro) *outro = 0;
  char path[1200], line[160]; if (!dir || strlen(dir) > 1050) return NULL;
  snprintf(path, sizeof path, "%s/orquestra.txt", dir); if (!regular(path, 65536)) return NULL;
  FILE* f = fopen(path, "rb"); if (!f) return NULL;
  if (!fgets(line, sizeof line, f) || strcmp(line, "TRSTRILHA/1\n")) { fclose(f); if (outro) *outro = 1; return NULL; }
  CtTrilha* t = calloc(1, sizeof *t); if (!t) { fclose(f); return NULL; }
  snprintf(t->dir, sizeof t->dir, "%s", dir); int ok = 1, n = 0;
  while (ok && fgets(line, sizeof line, f)) {
    if (!strchr(line, '\n')) { ok = 0; break; }
    if (line[0] == '#' || line[0] == '\n') continue;
    char c[8][16]; int k = sscanf(line, "%15s %15s %15s %15s %15s %15s %15s %15s", c[0], c[1], c[2], c[3], c[4], c[5], c[6], c[7]), id = 0, an = -1; Faixa fx = {0};
    ok = 0;
    if (k >= 5 && !strcmp(c[0], "M") && hexa(c[1], &id) && !t->m[id].tem && faixa(&fx, c + 2, k - 2)) { t->m[id] = fx; ok = 1; }
    else if (k >= 6 && !strcmp(c[0], "D") && t->nEx < 16 && hexa(c[1], &id) && hexa(c[2], &an) && faixa(&fx, c + 3, k - 3)) { t->ex[t->nEx++] = (Extra){id, an, fx}; ok = 1; }
    if (ok) {
      if (an >= 0) snprintf(path, sizeof path, "%s/%02X_%02X.mp3", dir, id, an); else snprintf(path, sizeof path, "%s/%02X.mp3", dir, id);
      ok = regular(path, MAX_MP3); n++;
    }
  }
  if (ferror(f)) ok = 0;
  fclose(f);
  if (!ok || !n) { CtTrilhaFree(t); fprintf(stderr, "[trilha] mapa ou arquivo inválido; música original\n"); return NULL; }
  CtTrilhaZera(t); fprintf(stderr, "[trilha] %d músicas\n", n); return t;
}
void CtTrilhaFree(CtTrilha* t) { if (t) { fecha(&t->agora); fecha(&t->saindo); fecha(&t->salvo); free(t); } }
void CtTrilhaZera(CtTrilha* t) {
  if (!t) return;
  fecha(&t->agora); fecha(&t->saindo); fecha(&t->salvo);
  t->song = -1; t->espera = t->zero = t->cand = t->ligada = t->saida = t->rampa = 0; t->anterior = -1; t->tempo = 0;
}
int CtTrilhaAntes(CtTrilha* t, const uint8_t* ram) {
  const int song = ram[0x80], toca = ram[0x53] != 0;          // $80 a música, $53 as pistas tocando, $BB a música guardada
  if (song != t->song) {
    const int velha = t->song, solta = t->agora && t->agora->fx->laco < 0 && song == 0xFF;   // a que toca uma vez termina de soar
    if (!solta) {
      if (t->saindo) fecha(&t->saindo);
      t->saindo = t->agora; t->agora = NULL; t->saida = SAIDA;
    }
    memcpy(t->pistas, ram + 2, 16); t->pistas[16] = ram[0x53];
    t->song = song; t->cand = ram[0xBB] == song; t->zero = 0; t->tempo = 0;
    t->espera = song < 255 ? (velha == -1 ? 2 : 1) : 0;
  }
  if (t->espera) {
    t->zero |= !toca || t->pistas[16] != ram[0x53] || memcmp(t->pistas, ram + 2, 16); t->tempo++;   // as pistas novas foram montadas
    const int retoma = t->cand && ram[0xBB] == 0xFF;
    if (toca && (t->zero || retoma || t->espera == 2 || t->tempo > 32040 * 4)) {
      t->espera = 0;
      if (t->saindo && t->saindo->id == ram[0xBB]) { fecha(&t->salvo); t->salvo = t->saindo; t->saindo = NULL; }
      if (retoma && t->salvo && t->salvo->id == song) { t->agora = t->salvo; t->salvo = NULL; }
      else {
        const Faixa* fx = &t->m[song]; int an = -1;
        for (int i = 0; i < t->nEx; i++) if (t->ex[i].id == song && t->ex[i].antes == t->anterior) { fx = &t->ex[i].f; an = t->anterior; }
        if (fx->tem) t->agora = abre(t, song, fx, an);
        if (t->agora) t->agora->vol = ram[0x4D];     // o volume pedido no começo; as mudanças escritas na música já estão na gravação
        if (getenv("CT_SNDTRACE")) fprintf(stderr, "[trilha] música %02X vol %d%s\n", song, ram[0x4D], !t->agora ? " do chip" : an >= 0 ? " (versão de depois)" : "");
      }
      t->rampa = t->agora && t->agora->pos > t->agora->fx->ini ? 0 : SAIDA;   // só a retomada entra em rampa
      if (song) t->anterior = song;
    }
  }
  t->ligada = t->agora && (toca || t->agora->fx->laco < 0) && !(ram[0x87] & 0x10);
  return t->agora && toca && !t->espera;
}
void CtTrilhaDepois(CtTrilha* t, const uint8_t* ram, int volume, int sum[2]) {
  const int64_t v = (int64_t)volume * ram[0xF161]; int s[2];
  if (t->agora && (t->ligada || t->rampa > 0)) {
    if (t->ligada) { if (t->rampa < SAIDA) t->rampa++; } else t->rampa--;
    amostra(t->agora, s);
    for (int c = 0; c < 2; c++) sum[c] += (int)(s[c] * v * t->agora->vol * t->agora->fx->ganho * t->rampa / (10000LL * 255 * 255 * SAIDA));
  }
  if (t->saindo && t->saida > 0) {
    amostra(t->saindo, s); t->saida--;
    for (int c = 0; c < 2; c++) sum[c] += (int)(s[c] * v * t->saindo->vol * t->saindo->fx->ganho * t->saida / (10000LL * 255 * 255 * SAIDA));
  }
}
