// voz.c - The Rainbow Shell: vozes nos golpes da batalha (ver voz.h). Código do The Rainbow Shell.
#include "voz.h"
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <limits.h>

#define DR_MP3_IMPLEMENTATION
#define DR_MP3_NO_STDIO_WARNINGS
#include "dr_mp3.h"   // decodificador de MP3 de David Reid (domínio público / MIT-0), um cabeçalho só

#define VOZ_MAX_ENTRADAS 1024   // o Misto com todos os inimigos soma 561; o lançador usa o mesmo teto (mods_audio.gd MAX_EVENTOS)
#define VOZ_MAX_TOCANDO  16

static const char* const NOME[7] = { "crono", "marle", "lucca", "robo", "frog", "ayla", "magus" };

typedef struct {        // um som decodificado, já na taxa da saída, estéreo
  int16_t* pcm; long frames; int falhou;
} VozSom;
typedef struct {        // uma linha do mapa
  char quem[16];        // nome do personagem ou "*" (técnicas duplas e triplas: qualquer um)
  char acao[16];        // "ataque", "critico" ou "t<n>"
  int atraso;           // frames relative to the declared phase
  int fase;             // 0=open, 1=animation, 2=target effect, 3..6=damage sets 0..3
  int grupo;            // 0 = sempre toca; 1 = uníssono, 2 = diálogo (modo Misto: o motor sorteia um dos dois a cada golpe)
  char arq[200];        // relativo a CT_VOZ_RAIZ
  VozSom som;
} VozEntrada;
typedef struct { VozSom* som; long pos; } VozTocando;   // pos < 0: ainda esperando o atraso

static int g_ini, g_hz = 48000, g_n, g_mapaErro;
static VozEntrada g_e[VOZ_MAX_ENTRADAS];
static VozTocando g_toc[VOZ_MAX_TOCANDO];
static char g_raiz[512];
static FILE* g_log;
static int g_quadro;    // o quadro do motor (field.c), para o registro de gravação CT_VOZ_CENAS e para "há voz tocando?"
static int g_ocupado;  // quadro em que a última voz enfileirada termina
static void vozMarca(const char* arq, const VozSom* som, long atrasoQuadros) {
  int fim = g_quadro + (int)atrasoQuadros + (int)(som->frames * 60 / g_hz);
  if (strstr(arq, "_voz") && fim > g_ocupado) g_ocupado = fim;   // só fala segura fala; efeito não
  static FILE* f = (FILE*)1;
  if (f == (FILE*)1) { const char* e = getenv("CT_VOZ_CENAS"); f = (e && *e) ? fopen(e, "w") : NULL; }
  if (f) { fprintf(f, "%d\t%s\n", g_quadro + (int)atrasoQuadros, arq); fflush(f); }
}
static int g_opcao;   // a opção do jogador (settings.h vozes), passada pelo field.c a cada quadro de som

void CtVozOpcao(int ligado) { g_opcao = ligado != 0; }

static int vozWav(const uint8_t* d, long n, int16_t** pcm, long* fr, int* ch, int* hz) {
  if (n < 44 || memcmp(d, "RIFF", 4) || memcmp(d + 8, "WAVE", 4)) return 0;
  long p = 12; int fmtOk = 0, bits = 0;
  while (p + 8 <= n) {
    long len = d[p + 4] | d[p + 5] << 8 | d[p + 6] << 16 | (long)d[p + 7] << 24;
    if (len > n - p - 8) return 0;
    const uint8_t* c = d + p + 8;
    if (!memcmp(d + p, "fmt ", 4) && len >= 16) {
      int tag = c[0] | c[1] << 8; *ch = c[2] | c[3] << 8; *hz = c[4] | c[5] << 8 | c[6] << 16 | c[7] << 24;
      bits = c[14] | c[15] << 8; fmtOk = (tag == 1 && bits == 16 && *ch >= 1 && *ch <= 2);
    } else if (!memcmp(d + p, "data", 4) && fmtOk) {
      if (p + 8 + len > n) len = n - p - 8;
      *fr = len / (2 * *ch);
      *pcm = (int16_t*)malloc((size_t)(*fr) * (size_t)(*ch) * 2 + 2);
      if (!*pcm) return 0;
      memcpy(*pcm, c, (size_t)(*fr) * (size_t)(*ch) * 2);   // PCM pequeno-endian (x86/ARM)
      return 1;
    }
    p += 8 + len + (len & 1);
  }
  return 0;
}

// Reject traversal and links in every component below the chosen root.
static int vozArquivoSeguro(const char* arq) {
  size_t n=strlen(arq);
  if (!n || n>199 || strspn(arq,"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_./-")!=n) return 0;
  const char* ext=strrchr(arq,'.');
  if (!ext || (strcmp(ext,".wav") && strcmp(ext,".mp3"))) return 0;
  char path[720]; size_t used=strlen(g_raiz);
  memcpy(path,g_raiz,used+1);
  const char* p=arq;
  while (*p) {
    const char* slash=strchr(p,'/'); size_t len=slash?(size_t)(slash-p):strlen(p);
    if (!len || (len==1 && p[0]=='.') || (len==2 && !memcmp(p,"..",2)) || used+len+2>sizeof path) return 0;
    path[used++]='/'; memcpy(path+used,p,len); used+=len; path[used]=0;
    struct stat st;
    if (lstat(path,&st) || (slash ? !S_ISDIR(st.st_mode) : !S_ISREG(st.st_mode))) return 0;
    if (!slash) return st.st_size>0 && st.st_size<=16777216L;
    p=slash+1;
  }
  return 0;
}

// Decodifica e converte para a taxa da saída, estéreo (interpolação linear: vozes curtas, sem pretensão de estúdio).
static void vozCarrega(VozSom* s, const char* arq) {
  if (!vozArquivoSeguro(arq)) { s->falhou=1; return; }
  char cam[720]; snprintf(cam, sizeof cam, "%s/%s", g_raiz, arq);
  FILE* f = fopen(cam, "rb"); if (!f) { s->falhou = 1; return; }
  if (fseek(f, 0, SEEK_END)) { fclose(f); s->falhou=1; return; }
  long n = ftell(f);
  if (n < 1 || n > 16777216L || fseek(f,0,SEEK_SET)) { fclose(f); s->falhou=1; return; }
  uint8_t* d = (uint8_t*)malloc((size_t)n + 1);
  if (!d || fread(d, 1, (size_t)n, f) != (size_t)n) { fclose(f); free(d); s->falhou = 1; return; }
  fclose(f);
  int16_t* in = NULL; long fr = 0; int ch = 0, hz = 0;
  if (!vozWav(d, n, &in, &fr, &ch, &hz)) {
    drmp3_config cfg; drmp3_uint64 tot = 0;
    in = drmp3_open_memory_and_read_pcm_frames_s16(d, (size_t)n, &cfg, &tot, NULL);
    if (in) { fr = (long)tot; ch = (int)cfg.channels; hz = (int)cfg.sampleRate; }
  }
  free(d);
  if (!in || fr <= 0 || hz < 8000 || hz > 192000 || ch < 1 || ch > 2 || fr > (long)hz * 60) { s->falhou = 1; if (in) free(in); return; }
  long out = (long)((double)fr * g_hz / hz);
  s->pcm = (int16_t*)malloc((size_t)out * 4 + 4);
  if (!s->pcm) { free(in); s->falhou = 1; return; }
  for (long i = 0; i < out; i++) {
    double t = (double)i * hz / g_hz; long a = (long)t; double k = t - a; long b = a + 1 < fr ? a + 1 : a;
    for (int c = 0; c < 2; c++) {
      int cc = ch == 1 ? 0 : c;
      double v = in[a * ch + cc] * (1 - k) + in[b * ch + cc] * k;
      s->pcm[i * 2 + c] = (int16_t)v;
    }
  }
  s->frames = out;
  free(in);   // (drmp3 usa malloc/free por padrão)
}

// Inimigos (22/12/2026): o mapa usa o personagem "inimigo" e a ação "<grupo>_<a|g|d>": a = ataque comum, g = técnica ou
// golpe forte, d = dor (levou dano). O grupo sai do id do inimigo (CtVozGrupoInimigo); id sem grupo fica em silêncio.
static int vozAcaoInimigoOk(const char* a) {
  size_t n = strlen(a);
  if (n < 5 || n > 14 || a[n-2] != '_' || !strchr("agdm", a[n-1])) return 0;
  return strspn(a, "abcdefghijklmnopqrstuvwxyz") == n - 2;
}
typedef struct { uint8_t id; const char* grupo; } VozGrupoId;
static const VozGrupoId VOZ_GRUPOS[] = {
  // chefes e voz-efeito
  {0xA9,"heckran"},{0x9B,"nizbel"},{0x9C,"nizbel"},{0xBD,"rusttyrant"},{0xD1,"gigagaia"},{0xB3,"zombor"},{0x93,"dragontank"},
  {0xBC,"blacktyrano"},{0x90,"yakra"},{0xC7,"yakra"},{0x0F,"mudimp"},{0xF6,"sonofsun"},{0x95,"golem"},{0xF3,"golem"},
  {0xBE,"maecerebro"},{0xF8,"robor"},{0xC0,"robor"},{0x92,"gato"},
  // chefes com fala (23/12/2026): Magus, Ozzie, Slash, Flea, Azala, Zeal, Dalton (ids conferidos no inventário de inimigos)
  {0xF9,"magus"},{0xFA,"magus"},{0xA6,"ozzie"},{0xA7,"ozzie"},{0xA8,"ozzie"},
  {0x9D,"slash"},{0x9E,"slash"},{0xA5,"slash"},{0xBA,"slash"},{0x9F,"flea"},{0xA0,"flea"},{0xBB,"flea"},{0xF0,"flea"},
  {0x9A,"azala"},{0x25,"zeal"},{0xB0,"zeal"},{0xA1,"dalton"},{0xA2,"dalton"},
  // 24/12/2026: Masa, Mune, os dois juntos, Spekkio (uma forma por id) e Johnny
  {0x97,"masa"},{0x98,"mune"},{0x99,"masamune"},{0xE0,"spekkio"},{0xE1,"spekkio"},{0xE2,"spekkio"},{0xE3,"spekkio"},{0xE4,"spekkio"},{0xE5,"spekkio"},{0xF4,"johnny"},
  // aves e morcegos
  {0x08,"aves"},{0x15,"aves"},{0x16,"aves"},{0x17,"aves"},{0x19,"aves"},{0x50,"aves"},{0x73,"aves"},
  // feras
  {0x03,"feras"},{0x1C,"feras"},{0x1D,"feras"},{0x79,"feras"},{0x7A,"feras"},{0xAC,"feras"},{0x7D,"feras"},{0x7E,"feras"},
  {0x7F,"feras"},{0x86,"feras"},{0x59,"feras"},{0x4A,"feras"},
  // dinossauros
  {0x01,"dinos"},{0x3D,"dinos"},{0x02,"dinos"},{0x7B,"dinos"},{0x81,"dinos"},{0x83,"dinos"},{0xAA,"dinos"},
  // insetos
  {0x04,"insetos"},{0x8C,"insetos"},{0x8D,"insetos"},{0x46,"insetos"},{0x53,"insetos"},
  // diabretes
  {0x0C,"diabretes"},{0x0D,"diabretes"},{0x0E,"diabretes"},{0x1A,"diabretes"},{0x1B,"diabretes"},{0x87,"diabretes"},
  {0x10,"diabretes"},{0x11,"diabretes"},{0x12,"diabretes"},{0x13,"diabretes"},{0xF2,"diabretes"},
  // répteis e anfíbios
  {0x1E,"repteis"},{0x4C,"repteis"},{0x4D,"repteis"},{0x4E,"repteis"},{0x4F,"repteis"},{0x91,"repteis"},{0xAB,"repteis"},
  {0x63,"repteis"},{0x22,"repteis"},{0x23,"repteis"},{0x24,"repteis"},{0xAF,"repteis"},
  // mortos-vivos
  {0x2B,"mortos"},{0x2C,"mortos"},{0x2D,"mortos"},{0x2E,"mortos"},{0x2F,"mortos"},{0x30,"mortos"},{0x8F,"mortos"},{0x51,"mortos"},
  // plantas
  {0x26,"plantas"},{0x27,"plantas"},{0x28,"plantas"},{0x5D,"plantas"},{0x5E,"plantas"},{0x70,"plantas"},
  // pedra
  {0x5F,"pedra"},{0x5B,"pedra"},{0x5C,"pedra"},{0x61,"pedra"},{0x62,"pedra"},
  // humanoides comuns
  {0x05,"humanoides"},{0x4B,"humanoides"},{0x33,"humanoides"},{0x34,"humanoides"},{0x31,"humanoides"},{0x72,"humanoides"},
  {0x74,"humanoides"},{0x75,"humanoides"},{0x76,"humanoides"},{0x8E,"humanoides"},{0x39,"humanoides"},{0x71,"humanoides"},
  // grandes bestas
  {0x6D,"bestas"},{0x88,"bestas"},{0x20,"bestas"},{0x84,"bestas"},
  // robôs comuns
  {0x06,"robos"},{0x07,"robos"},{0x09,"robos"},{0x32,"robos"},{0x54,"robos"},{0x55,"robos"},{0x56,"robos"},{0x69,"robos"},
  {0x6A,"robos"},{0x6B,"robos"},{0x6C,"robos"},{0x89,"robos"},{0x8A,"robos"},{0x8B,"robos"},{0x80,"robos"},{0x94,"robos"},
  {0x96,"robos"},{0xD5,"robos"},{0xD6,"robos"},{0xD9,"robos"},{0xC1,"robos"},{0xCF,"robos"},{0xD0,"robos"},{0x7C,"robos"},
  {0x52,"robos"},{0x68,"robos"},{0xF5,"robos"},
};
const char* CtVozGrupoInimigo(int enemyId) {
  for (size_t i = 0; i < sizeof VOZ_GRUPOS / sizeof VOZ_GRUPOS[0]; i++) if (VOZ_GRUPOS[i].id == enemyId) return VOZ_GRUPOS[i].grupo;
  return NULL;
}

void CtVozInit(int outHz) {
  if (g_ini) return;
  g_ini = 1;
  if (outHz >= 8000 && outHz <= 192000) g_hz = outHz;
  const char* lg = getenv("CT_VOZ_LOG");
  if (lg && *lg) g_log = fopen(lg, "w");
  const char* mapa = getenv("CT_VOZ_MAPA");
  const char* raiz = getenv("CT_VOZ_RAIZ");
  if (!mapa || !*mapa) return;
  if (!raiz || !*raiz || strlen(raiz) >= sizeof g_raiz) {
    g_mapaErro=1; fprintf(stderr,"voz: raiz externa obrigatoria\n"); return;
  }
  snprintf(g_raiz,sizeof g_raiz,"%s",raiz);
  FILE* f = fopen(mapa, "r");
  if (!f) { g_mapaErro=1; fprintf(stderr,"voz: mapa nao abriu\n"); return; }
  char l[512]; int good=1;
  while (fgets(l,sizeof l,f)) {
    size_t n=strlen(l);
    if (!n || l[n-1]!='\n') { good=0; break; }
    l[--n]=0; if(n && l[n-1]=='\r') l[--n]=0;
    if (!n || l[0]=='#') continue;
    char* q=l; char* a=strchr(q,'\t');
    if (!a) {good=0;break;} *a++=0;
    char* delay=strchr(a,'\t');
    if (!delay) {good=0;break;} *delay++=0;
    char* arq=strchr(delay,'\t');
    if (!arq) {good=0;break;} *arq++=0;
    int fase=0, grupo=0;
    char* phase=strchr(arq,'\t');
    if (phase) {
      *phase++=0;
      char* gr=strchr(phase,'\t');       // 6ª coluna opcional (modo Misto): "uni" ou "dia"
      if (gr) {
        *gr++=0;
        if (!strcmp(gr,"uni")) grupo=1; else if (!strcmp(gr,"dia")) grupo=2; else {good=0;break;}
        if (a[0]!='t' || strcmp(phase,"abertura")) {good=0;break;}
      }
      if (!strcmp(phase,"abertura")) fase=0;
      else if (!strcmp(phase,"animacao")) fase=1;
      else if (!strcmp(phase,"efeito")) fase=2;
      else if (strlen(phase)==5 && !strncmp(phase,"dano",4) && phase[4]>='0' && phase[4]<='3') fase=3+phase[4]-'0';
      else {good=0;break;}
      if (a[0]!='t' && fase!=0) {good=0;break;}
    }
    if (!*q || strlen(q)>15 || !*a || strlen(a)>15 || !*delay || strlen(delay)>4 || !*arq || strlen(arq)>199 || g_n>=VOZ_MAX_ENTRADAS) {good=0;break;}
    if (strcmp(q,"*") && strspn(q,"abcdefghijklmnopqrstuvwxyz")!=strlen(q)) {good=0;break;}
    if (!strcmp(q,"inimigo")) { if (!vozAcaoInimigoOk(a)) {good=0;break;} }
    else if (strcmp(a,"ataque") && strcmp(a,"critico") && !(a[0]=='t' && a[1]>='1' && a[1]<='9' && strlen(a)<=4 && strspn(a+1,"0123456789")==strlen(a+1))) {good=0;break;}
    if (strspn(delay,"0123456789")!=strlen(delay) || !vozArquivoSeguro(arq)) {good=0;break;}
    int at=atoi(delay);
    for (int i=0;i<g_n;++i) if (!strcmp(g_e[i].quem,q) && !strcmp(g_e[i].acao,a) && g_e[i].atraso==at && !strcmp(g_e[i].arq,arq) && g_e[i].fase==fase && g_e[i].grupo==grupo) good=0;
    if (!good) break;
    VozEntrada* e=&g_e[g_n++];
    snprintf(e->quem,sizeof e->quem,"%s",q); snprintf(e->acao,sizeof e->acao,"%s",a);
    e->atraso=at; e->fase=fase; e->grupo=grupo; snprintf(e->arq,sizeof e->arq,"%s",arq);
  }
  if (ferror(f) || !g_n) good=0;
  fclose(f);
  if (!good) {g_n=0;g_mapaErro=1;fprintf(stderr,"voz: mapa externo recusado integralmente\n");return;}
  fprintf(stderr,"voz: mapa externo aceito, %d eventos\n",g_n);
}

int CtVozLigado(void) {
  if (!g_ini || !g_n || g_mapaErro) return 0;
  const char* e = getenv("CT_VOZES");
  if (e && *e) return !strcmp(e,"1");
  return g_opcao;
}

#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* The lazy loader is NOT forced by a diagnostic. Unread/failed rows are
 * distinguished from decoded PCM; completeness is separate from the digest.
 * Row order matters (mix saturation and the sixteen-slot limit). */
int CtVozEffectiveDigest(uint8_t out[32], unsigned* unresolved, unsigned* playing) {
  if(unresolved)*unresolved=0;if(playing)*playing=0;
  if(!out||!unresolved||!playing)return 0;memset(out,0,32);
  if(!g_ini||g_mapaErro||g_n<0||g_n>VOZ_MAX_ENTRADAS)return 0;
  static uint8_t manifest[20+VOZ_MAX_ENTRADAS*80]; memset(manifest,0,sizeof manifest);
  memcpy(manifest,"TRSVOZ01",8);CtTeStatePut32(manifest+8,(uint32_t)g_hz);
  CtTeStatePut32(manifest+12,(uint32_t)CtVozLigado());CtTeStatePut32(manifest+16,(uint32_t)g_n);
  unsigned missing=0,active=0;
  for(int i=0;i<g_n;i++){
    const VozEntrada* e=&g_e[i];const VozSom* s=&e->som;
    uint8_t* b=manifest+20+80*(size_t)i;
    memcpy(b,e->quem,strlen(e->quem));memcpy(b+16,e->acao,strlen(e->acao));
    CtTeStatePut32(b+32,(uint32_t)e->atraso);CtTeStatePut32(b+36,(uint32_t)e->fase);
    unsigned status=s->falhou?2u:s->pcm?1u:0u;
    CtTeStatePut32(b+40,status);
    if(status!=1){missing++;continue;}
    if(s->frames<=0||s->frames>(long)g_hz*60)return 0;
    CtTeStatePut32(b+44,(uint32_t)s->frames);
    size_t bytes=(size_t)s->frames*4;const uint16_t endian=1;
    if(*(const uint8_t*)&endian)CtTeSha256((const uint8_t*)s->pcm,bytes,b+48);
    else {uint8_t* le=malloc(bytes);if(!le)return 0;
      for(size_t j=0;j<bytes/2;j++){uint16_t v=(uint16_t)s->pcm[j];le[j*2]=(uint8_t)v;le[j*2+1]=(uint8_t)(v>>8);}
      CtTeSha256(le,bytes,b+48);free(le);}
  }
  for(int i=0;i<VOZ_MAX_TOCANDO;i++)if(g_toc[i].som)active++;
  CtTeSha256(manifest,20+80*(size_t)g_n,out);*unresolved=missing;*playing=active;return 1;
}
#endif

// Modo Misto (duplas e triplas): quando o mapa tem, para a mesma técnica, linhas de uníssono (grupo 1) e de diálogo (grupo 2),
// a cada golpe o motor sorteia um dos dois: diálogo em CT_VOZ_MISTO_DIALOGO % dos sorteios (padrão 33: como o sorteio só vale depois de um uníssono, dá 25% dos golpes
// no total, 3 uníssonos para 1 diálogo), nunca dois diálogos seguidos. Linhas sem grupo (0) tocam sempre. g_modo: 0 = sem sorteio (toca tudo), 1 = só uníssono, 2 = só diálogo.
static int g_modo, g_ultModo, g_ultDialogo, g_mistoPct = -1;
static uint32_t g_mistoSem = 0xA11CE5EDu;
static unsigned mistoSorteio(void) { g_mistoSem ^= g_mistoSem << 13; g_mistoSem ^= g_mistoSem >> 17; g_mistoSem ^= g_mistoSem << 5; return g_mistoSem; }
static int vozCasa(const VozEntrada* e, const char* quem, const char* acao) {
  if (e->grupo && g_modo && e->grupo != g_modo) return 0;
  return (!strcmp(e->quem, "*") || !strcmp(e->quem, quem)) && !strcmp(e->acao, acao);
}
static int vozSorteiaModo(const char* quem, const char* acao, int fase) {
  int uni = 0, dia = 0;
  for (int i = 0; i < g_n; i++) {
    const VozEntrada* e = &g_e[i];
    if (!e->grupo || e->fase != fase || strcmp(e->acao, acao) || (strcmp(e->quem, "*") && strcmp(e->quem, quem))) continue;
    if (e->grupo == 1) uni = 1; else dia = 1;
  }
  if (!uni || !dia) return 0;
  if (g_mistoPct < 0) {
    const char* e = getenv("CT_VOZ_MISTO_DIALOGO"); int v = (e && *e) ? atoi(e) : 33;
    g_mistoPct = v < 0 ? 0 : v > 100 ? 100 : v;
  }
  int modo = (!g_ultDialogo && (int)(mistoSorteio() % 100u) < g_mistoPct) ? 2 : 1;
  g_ultDialogo = modo == 2;
  return modo;
}

static void vozAcaoInt(int frame, int charId, int techId, int crit, int impacto, int fase) {
  if (!g_ini) CtVozInit(0);
  if (charId < 0 || charId > 6) return;
  const char* quem = NOME[charId];
  char acao[16];
  if (techId > 0) snprintf(acao, sizeof acao, "t%d", techId);
  else snprintf(acao, sizeof acao, "%s", crit ? "critico" : "ataque");
  g_modo = fase == 0 && !impacto && techId > 0 ? vozSorteiaModo(quem, acao, fase) : 0;
  if (g_modo) g_ultModo = g_modo;
  int n = 0;
  for (int i = 0; i < g_n; i++) n += vozCasa(&g_e[i], quem, acao) && g_e[i].fase==fase;
  if (n == 0 && techId == 0 && crit) {       // sem voz própria de crítico: a do ataque
    snprintf(acao, sizeof acao, "ataque");
    for (int i = 0; i < g_n; i++) n += vozCasa(&g_e[i], quem, acao);
  }
  // Existing maps used action-open offsets. For physical impacts, the earliest
  // matched sound starts now, retaining spacing between the authored clips.
  int origem = 0;
  if (impacto && n > 0) {
    origem = INT_MAX;
    for (int i = 0; i < g_n; i++)
      if (vozCasa(&g_e[i], quem, acao) && g_e[i].atraso < origem) origem = g_e[i].atraso;
  }
  int lig = CtVozLigado();
  if (g_log) { fprintf(g_log, "quadro=%d personagem=%s tecnica=%d critico=%d acao=%s arquivos=%d %s fase=%s", frame, quem,
                       techId, crit, acao, n, lig ? "toca" : "desligado", impacto ? "impacto" : fase==1 ? "animacao" : fase==2 ? "efeito" : fase==3 ? "dano0" : fase==4 ? "dano1" : fase==5 ? "dano2" : fase==6 ? "dano3" : "abertura");
                       if (g_modo) fprintf(g_log, " modo=%s", g_modo == 2 ? "dialogo" : "unissono");
                       fprintf(g_log, "\n"); fflush(g_log); }
  if (!lig || n == 0) return;
  for (int i = 0; i < g_n; i++) {
    VozEntrada* e = &g_e[i];
    if (!vozCasa(e, quem, acao) || e->fase!=fase) continue;
    if (!e->som.pcm && !e->som.falhou) vozCarrega(&e->som, e->arq);
    if (e->som.falhou) continue;
    vozMarca(e->arq, &e->som, e->atraso - origem);
    int k = 0;
    for (; k < VOZ_MAX_TOCANDO; k++) if (!g_toc[k].som) break;
    if (k == VOZ_MAX_TOCANDO) break;
    g_toc[k].som = &e->som; g_toc[k].pos = -(long)(e->atraso - origem) * g_hz / 60;
  }
}

static void vozAcao(int frame, int charId, int techId, int crit, int impacto, int fase) {
  vozAcaoInt(frame, charId, techId, crit, impacto, fase);
  g_modo = 0;
}

void CtVozAcao(int frame, int charId, int techId, int crit) {
  vozAcao(frame, charId, techId, crit, 0, 0);
}

void CtVozImpacto(int frame, int charId, int crit) {
  vozAcao(frame, charId, 0, crit, 1, 0);
}

void CtVozInimigo(int frame, int enemyId, int tipo) {
  if (!g_ini) CtVozInit(0);
  if (tipo != 'a' && tipo != 'g' && tipo != 'd' && tipo != 'm') return;
  const char* grupo = CtVozGrupoInimigo(enemyId);
  if (!grupo) return;
  char acao[16]; snprintf(acao, sizeof acao, "%s_%c", grupo, tipo);
  int n = 0;
  for (int i = 0; i < g_n; i++) n += vozCasa(&g_e[i], "inimigo", acao) && g_e[i].fase == 0;
  int lig = CtVozLigado();
  if (g_log) { fprintf(g_log, "quadro=%d inimigo=%02X grupo=%s acao=%s arquivos=%d %s\n", frame, enemyId, grupo, acao, n, lig ? "toca" : "desligado"); fflush(g_log); }
  if (!lig || n == 0) return;
  // Não cansa (28/12/2026): a fala de um chefe é rara e nunca atropela outra voz. Derrota ('m') sempre toca. As demais passam por
  // três filtros: (1) no mínimo 5 s desde qualquer fala de chefe e 10 s desde a última dor; (2) sorteio (daqui, nunca o do jogo):
  // dor 1 em 3, ataque e golpe 1 em 2; (3) se há voz de personagem tocando ou na fila, espera ela acabar (+0,2 s), e se a espera
  // passar de 3 s a fala é calada (já não faz sentido). "logo depois do ataque": o grito do herói termina, então o chefe reage.
  static int ultDor = -100000, ultQualquer = -100000; static uint32_t sorteio = 0xC0FFEE11u;
  int esperaQuadros = 0;
  static int sempre = -1; if (sempre < 0) { const char* e = getenv("CT_VOZ_FALA_SEMPRE"); sempre = e && *e == '1'; }   // teste/demonstração: sem filtros
  if (tipo != 'm' && !sempre) {
    if (frame >= ultQualquer && frame - ultQualquer < 300) { if (g_log) { fprintf(g_log, "  calada: outra fala de chefe há menos de 5 s\n"); fflush(g_log); } return; }
    if (tipo == 'd' && frame >= ultDor && frame - ultDor < 600) { if (g_log) { fprintf(g_log, "  dor calada: muito perto da anterior\n"); fflush(g_log); } return; }
    sorteio ^= (uint32_t)frame * 2246822519u; if (!sorteio) sorteio = 0xC0FFEE11u;
    sorteio ^= sorteio << 13; sorteio ^= sorteio >> 17; sorteio ^= sorteio << 5;
    unsigned modulo = tipo == 'd' ? 3u : 2u;
    if ((sorteio >> 8) % modulo != 0) { if (g_log) { fprintf(g_log, "  calada: sorteio\n"); fflush(g_log); } return; }
  }
  if (g_ocupado > g_quadro) {
    esperaQuadros = g_ocupado - g_quadro + 12;
    if (tipo != 'm' && !sempre && esperaQuadros > 180) { if (g_log) { fprintf(g_log, "  calada: voz de personagem ainda por %d quadros\n", esperaQuadros); fflush(g_log); } return; }
    if (g_log) { fprintf(g_log, "  espera %d quadros (voz de personagem)\n", esperaQuadros); fflush(g_log); }
  }
  // Mais de uma fala para a mesma ação (chefes): toca uma só por vez (ataque em rodízio, dor em sorteio), para não falarem todas juntas.
  static unsigned rod[64]; static char rodAcao[64][16]; int ri = 0;
  for (; ri < 63 && rodAcao[ri][0] && strcmp(rodAcao[ri], acao); ri++) {}
  if (!rodAcao[ri][0]) snprintf(rodAcao[ri], sizeof rodAcao[ri], "%s", acao);
  int vez = n > 1 && tipo != 'd' ? (int)(rod[ri]++ % (unsigned)n) : -1, visto = 0;
  // Dor: sorteio (daqui, nunca o do jogo) sem repetir a última que soou deste grupo; a vez calada pode repetir.
  static int ultFala[64]; static uint32_t sem = 0x5EED1D0Eu;   // ultFala: índice no mapa + 1 (0 = nenhuma ainda)
  if (tipo == 'd' && n > 1) {
    static int cand[VOZ_MAX_ENTRADAS]; int nc = 0;
    for (int i = 0, v = 0; i < g_n; i++) if (vozCasa(&g_e[i], "inimigo", acao) && g_e[i].fase == 0) { if (i + 1 != ultFala[ri]) cand[nc++] = v; v++; }
    sem ^= (uint32_t)frame * 2654435761u; if (!sem) sem = 0x5EED1D0Eu;
    sem ^= sem << 13; sem ^= sem >> 17; sem ^= sem << 5;
    vez = cand[(sem >> 8) % (unsigned)nc];
  }
  for (int i = 0; i < g_n; i++) {
    VozEntrada* e = &g_e[i];
    if (!vozCasa(e, "inimigo", acao) || e->fase != 0) continue;
    if (vez >= 0 && visto++ != vez) continue;
    if (g_log) { fprintf(g_log, "  fala=%s\n", e->arq); fflush(g_log); }
    if (!e->som.pcm && !e->som.falhou) vozCarrega(&e->som, e->arq);
    if (e->som.falhou) continue;
    if (tipo == 'd' && !strstr(e->arq, "Silencio")) { ultDor = frame; ultFala[ri] = i + 1; }   // a vez calada não segura a próxima
    if (!strstr(e->arq, "Silencio")) ultQualquer = frame;
    vozMarca(e->arq, &e->som, e->atraso + esperaQuadros);
    int k = 0;
    for (; k < VOZ_MAX_TOCANDO; k++) if (!g_toc[k].som) break;
    if (k == VOZ_MAX_TOCANDO) break;
    g_toc[k].som = &e->som; g_toc[k].pos = -(long)(e->atraso + esperaQuadros) * g_hz / 60;
  }
}

// ---- Reações do grupo (25/12/2026): um herói fala quando leva um golpe forte ou quando um amigo cai. Só lê a luta: o
// sorteio é daqui (nunca o do jogo). Mapa próprio, CT_VOZ_REACAO_MAPA: personagem TAB situacao (dor|caiu) TAB arquivo.
// CT_VOZ_REACAO: 0 desligado, 1 pouco, 2 normal (padrão), 3 sempre (teste e demonstração).
typedef struct { char quem[16], sit[8]; VozEntrada e; } VozReacao;
static VozReacao g_rea[64]; static int g_reaN = -1, g_reaNivel = 2;
static uint32_t g_reaSem = 0x5EED1225u;
static unsigned reaSorteio(void) { g_reaSem ^= g_reaSem << 13; g_reaSem ^= g_reaSem >> 17; g_reaSem ^= g_reaSem << 5; return g_reaSem; }
static void reaLe(void) {
  g_reaN = 0;
  const char* nv = getenv("CT_VOZ_REACAO"); if (nv && *nv >= '0' && *nv <= '3') g_reaNivel = *nv - '0';
  const char* m = getenv("CT_VOZ_REACAO_MAPA"); FILE* f = (m && *m && g_raiz[0]) ? fopen(m, "r") : NULL;
  if (!f) return;
  char l[512];
  while (g_reaN < 64 && fgets(l, sizeof l, f)) {
    char q[16], s[8], a[200];
    if (l[0] == '#' || sscanf(l, "%15[a-z]\t%7[a-z]\t%199[^\r\n]", q, s, a) != 3 || !vozArquivoSeguro(a)) continue;
    VozReacao* r = &g_rea[g_reaN++]; memset(r, 0, sizeof *r);
    snprintf(r->quem, sizeof r->quem, "%s", q); snprintf(r->sit, sizeof r->sit, "%s", s); snprintf(r->e.arq, sizeof r->e.arq, "%s", a);
  }
  fclose(f); fprintf(stderr, "voz: %d reacoes do grupo, nivel %d\n", g_reaN, g_reaNivel);
}
static int reaToca(int frame, int charId, const char* sit) {
  static int ult = -1; int cand[64], n = 0;
  if (charId < 0 || charId > 6) return 0;
  for (int i = 0; i < g_reaN; i++) if (!strcmp(g_rea[i].quem, NOME[charId]) && !strcmp(g_rea[i].sit, sit)) cand[n++] = i;
  if (n > 1) for (int i = 0; i < n; i++) if (cand[i] == ult) { cand[i] = cand[--n]; break; }   // não repete a última frase
  if (!n) return 0;
  int c = cand[reaSorteio() % (unsigned)n]; VozEntrada* e = &g_rea[c].e;
  if (!e->som.pcm && !e->som.falhou) vozCarrega(&e->som, e->arq);
  if (e->som.falhou) return 0;
  ult = c; vozMarca(e->arq, &e->som, 0);
  if (g_log) { fprintf(g_log, "quadro=%d reacao=%s situacao=%s fala=%s\n", frame, NOME[charId], sit, e->arq); fflush(g_log); }
  for (int k = 0; k < VOZ_MAX_TOCANDO; k++) if (!g_toc[k].som) { g_toc[k].som = &e->som; g_toc[k].pos = 0; break; }
  return 1;
}
static int g_golpe[3];
void CtVozGolpe(int lugar, int valor) { if (lugar >= 0 && lugar < 3 && valor > 0) g_golpe[lugar] += valor; }   // o número de dano apareceu (1 s antes de o HP baixar)
void CtVozQuadro(int quadro) { g_quadro = quadro; }
void CtVozGrupo(int frame, const int hp[3], const int max[3], const int quem[3], const int apto[3]) {
  static int ant[3], antQuem[3] = {-1,-1,-1}, ultQ = -1, ultFala = -100000, dores, pend = -1, pendQuem, pendAte;
  if (!g_ini) CtVozInit(0);
  if (g_reaN < 0) reaLe();
  if (!g_reaN || !g_reaNivel || !CtVozLigado()) return;
  if (frame <= ultQ) { dores = 0; pend = -1; ultFala = -100000; g_golpe[0] = g_golpe[1] = g_golpe[2] = 0; for (int i = 0; i < 3; i++) antQuem[i] = -1; }   // outra luta
  ultQ = frame;
  static const int pctDor[4] = {0,15,35,100}, pctCaiu[4] = {0,60,100,100}, folga[4] = {0,960,480,240}, pctGolpe[4] = {0,25,20,0};   // (3 = qualquer golpe)
  for (int i = 0; i < 3; i++) {
    int q = quem[i];
    if (q < 0 || q > 6 || max[i] <= 0) { antQuem[i] = -1; continue; }
    const int golpe = g_golpe[i]; g_golpe[i] = 0;
    if (antQuem[i] == q && ant[i] > 0 && hp[i] <= 0) {               // caiu: fala um sobrevivente
      int v[3], n = 0; for (int j = 0; j < 3; j++) if (j != i && hp[j] > 0 && apto[j] && quem[j] >= 0 && quem[j] <= 6) v[n++] = quem[j];
      if (n && (int)(reaSorteio() % 100) < pctCaiu[g_reaNivel]) { pend = 1; pendQuem = v[reaSorteio() % (unsigned)n]; pendAte = frame + 180; }
    } else if (golpe > 0 && golpe < hp[i] && pend != 1 && golpe * 100 >= max[i] * pctGolpe[g_reaNivel] && apto[i] &&
               frame - ultFala >= folga[g_reaNivel] && (g_reaNivel == 3 || dores < 3) && (int)(reaSorteio() % 100) < pctDor[g_reaNivel]) {
      pend = 0; pendQuem = q; pendAte = frame + 30;
    }
    ant[i] = hp[i]; antQuem[i] = q;
  }
  if (pend < 0) return;
  if (g_quadro < g_ocupado) { if (frame > pendAte) pend = -1; return; }   // outra voz manda: espera um pouco ou desiste
  if (reaToca(frame, pendQuem, pend ? "caiu" : "dor")) { ultFala = frame; if (!pend) dores++; }
  pend = -1;
}

void CtVozFase(int frame, int charId, int techId, int fase) {
  if (techId>0 && techId<=116 && fase>=1 && fase<=6) vozAcao(frame,charId,techId,0,0,fase);
}

void CtVozMixGain(int16_t* buf, int frames, int gain) {
  if (gain<0) gain=0; if (gain>100) gain=100;
  if (!CtVozLigado()) { memset(g_toc,0,sizeof g_toc); return; }
  for (int k = 0; k < VOZ_MAX_TOCANDO; k++) {
    VozTocando* t = &g_toc[k];
    if (!t->som) continue;
    for (int i = 0; i < frames; i++, t->pos++) {
      if (t->pos < 0) continue;
      if (t->pos >= t->som->frames) { t->som = NULL; break; }
      for (int c = 0; c < 2; c++) {
        int v = buf[i * 2 + c] + t->som->pcm[t->pos * 2 + c]*gain/100;
        buf[i * 2 + c] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
      }
    }
  }
}

void CtVozMix(int16_t* buf, int frames) { CtVozMixGain(buf,frames,100); }

int CtVozConfere(void) {
  if (!g_ini) CtVozInit(0);
  if (g_mapaErro || !g_n) { fprintf(stderr,"voz-confere: mapa ausente ou recusado\n"); return 1; }
  int ok = 0, falhas = 0; double seg = 0;
  for (int i = 0; i < g_n; i++) {
    VozEntrada* e = &g_e[i];
    if (!e->som.pcm && !e->som.falhou) vozCarrega(&e->som, e->arq);
    if (e->som.falhou) { falhas++; fprintf(stderr, "voz: FALHOU %s\n", e->arq); }
    else { ok++; seg += (double)e->som.frames / g_hz; }
  }
  printf("voz-confere: linhas=%d decodificadas=%d falhas=%d duracao_total=%.1fs\n", g_n, ok, falhas, seg);
  // A mistura: um ataque do Crono com a opção como está (CT_VOZES), 10 s de saída em silêncio; conta as amostras que
  // deixaram de ser zero. Desligado tem que dar 0 (o controle); ligado, > 0.
  long naoZero = 0; int fr = g_hz / 60;
  int16_t* b = (int16_t*)calloc((size_t)fr * 2, sizeof(int16_t));
  if (b) {
    CtVozAcao(0, 0, 0, 0);
    for (int q = 0; q < 600; q++) {
      memset(b, 0, (size_t)fr * 4);
      CtVozMix(b, fr);
      for (int i = 0; i < fr * 2; i++) naoZero += b[i] != 0;
    }
    free(b);
  }
  printf("voz-mistura: vozes=%s amostras_com_som=%ld\n", CtVozLigado() ? "ligadas" : "desligadas", naoZero);
  return falhas;
}

// Agenda das falas, sem som: para cada técnica de `de` a `ate`, abre a ação (como na luta) e imprime, de cada som que
// entrou na fila de tocar, a amostra em que começa e em que termina (na taxa da saída). Serve para provar que as falas
// em diálogo das duplas e triplas tocam uma depois da outra. Exige as vozes ligadas (CT_VOZES=1). Volta o nº de falhas.
int CtVozSequencia(int de, int ate) {
  if (!g_ini) CtVozInit(0);
  int falhas = 0;
  for (int t = de; t <= ate; t++) {
    memset(g_toc, 0, sizeof g_toc);
    CtVozAcao(0, 0, t, 0);
    int n = 0;
    for (int k = 0; k < VOZ_MAX_TOCANDO; k++) {
      VozTocando* x = &g_toc[k];
      if (!x->som) continue;
      const char* arq = "?";
      for (int i = 0; i < g_n; i++) if (&g_e[i].som == x->som) { arq = g_e[i].arq; break; }
      long ini = -x->pos;
      printf("voz-sequencia: t%d inicio=%ld fim=%ld arquivo=%s\n", t, ini, ini + x->som->frames, arq);
      n++;
    }
    if (n == 0) { printf("voz-sequencia: t%d sem som\n", t); falhas++; }
  }
  memset(g_toc, 0, sizeof g_toc);
  printf("voz-sequencia: taxa=%d tecnicas=%d..%d falhas=%d\n", g_hz, de, ate, falhas);
  return falhas;
}
