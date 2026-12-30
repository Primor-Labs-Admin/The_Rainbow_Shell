#include "texto_jogo.h"
#include "idioma.h"
#include "ct_abalone_window.h"
// menu_wide.c -- see menu_wide.h. The Rainbow Shell, "menus_amplos": the X menu across the whole widescreen picture.
// Everything drawn here is the layout's own (panels, bars, the font, the icons) except what the game itself shows in
// its menu at run time: the party's field sprites, the item names, categories and descriptions, the menu's own labels
// (all read from the player's data, so a translation mod reaches them), and the item-type glyphs of the menu font.
#include "menu_wide.h"
#include "menu_wide_builtin.h"
#include "ct_vm.h"
#include "sprite_png.h"
#include "ct_ui.h"
#include "ct_ui_m.h"
#include "romview.h"
#include "ct_te_minimap.h"   // CtTeUiTema: the interface chosen in the host, live
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
#include "ct_te_state_store.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <math.h>
#include <errno.h>

#define WH 224
#define WMAXW 544    /* motion.h CT_MOT_W: the widest picture the host takes */

typedef struct { float pct; int off; } Coord;          // pct% of the picture's side + off pixels
typedef struct { Coord c[4]; int ok; } Rect;           // x0 y0 x1 y1
typedef struct { int x0, y0, x1, y1; } Box;

enum { C_FUNDO1, C_FUNDO2, C_PAINEL, C_BORDA, C_TEXTO, C_FRACO, C_OURO, C_USAVEL, C_SOMBRA, C_BARRA_PV, C_BARRA_PM,
       C_BARRA_FUNDO, C_N };
static const char* kCorNome[C_N] = { "fundo1", "fundo2", "painel", "borda", "texto", "fraco", "ouro", "usavel",
                                     "sombra", "barra_pv", "barra_pm", "barra_fundo" };

static struct {
  int tried, ready, builtin;   // builtin: the layout built into the engine (no mod folder)
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  uint8_t loadedText[32];
#endif
  char dir[1024];
  uint8_t cor[C_N][3];
  uint8_t arco[8][3]; int nArco;
  int painelAlfa;                                       // 0..255: the panels over the background
  Rect opcoes, grupo, previa, tempo;                    // [principal]
  Rect iGrupo, iLista, iDesc;                           // [itens]
  char rotulo[6][48];                                   // the six ribbon options (UTF-8)
  char dica[6][96];
  char nv[16], pv[16], pm[16];                          // the party card's labels
  char atrib[7][24];                                    // the seven stats (Equip/Status preview)
  uint8_t font[256][8]; uint8_t adv[256]; int fontOk;  // fonte.png: rows as bit masks (bit 7 = left), advances
  uint8_t* icon[6]; uint8_t iconPal[6][768]; int iconW[6], iconH[6];
} L;

// ---------------------------------------------------------------- layout file
static void trim(char* s) {
  char* a = s; while (*a == ' ' || *a == '\t') a++;
  if (a != s) memmove(s, a, strlen(a) + 1);
  size_t n = strlen(s); while (n && (s[n - 1] == ' ' || s[n - 1] == '\t' || s[n - 1] == '\r' || s[n - 1] == '\n')) s[--n] = 0;
}
static int hexCor(const char* s, uint8_t out[3]) {
  while (*s == ' ' || *s == '#') s++;
  unsigned v; char tail;
  if (strlen(s) != 6 || strspn(s, "0123456789abcdefABCDEF") != 6 || sscanf(s, "%6x%c", &v, &tail) != 1) return 0;
  out[0] = (uint8_t)(v >> 16); out[1] = (uint8_t)(v >> 8); out[2] = (uint8_t)v; return 1;
}
static int parseCoord(const char* s, Coord* c) {
  char* e; double v;
  while (isspace((unsigned char)*s)) s++;
  errno = 0; v = strtod(s, &e);
  if (e == s || errno || !isfinite(v) || v < -544 || v > 544) return 0;
  if (*e == '%') {
    if (v < 0 || v > 100) return 0;
    c->pct = (float)v; c->off = 0; e++;
    while (isspace((unsigned char)*e)) e++;
    if (*e == '+' || *e == '-') {
      char* e2; errno = 0; long o = strtol(e, &e2, 10);
      if (e2 == e || errno || o < -544 || o > 544) return 0;
      c->off = (int)o; e = e2;
    }
  } else { c->pct = (*s == '-') ? 100 : 0; c->off = (int)v; }
  while (isspace((unsigned char)*e)) e++;
  return *e == 0;
}
static Rect parseRect(const char* s) {
  Rect r = {0}; char b[256]; char* p;
  if (strlen(s) >= sizeof b) return r;
  memcpy(b, s, strlen(s)+1); p = b;
  for (int i = 0; i < 4; i++) {
    char* comma = strchr(p, ',');
    if ((i < 3 && !comma) || (i == 3 && comma)) return r;
    if (comma) *comma = 0;
    if (!parseCoord(p, &r.c[i])) return r;
    if (comma) p = comma + 1;
  }
  r.ok = 1; return r;
}
static Box boxOf(const Rect* r, int W) {
  int side[4] = { W, WH, W, WH }, v[4];
  for (int i = 0; i < 4; i++) v[i] = (int)(r->c[i].pct * side[i] / 100.0f + (r->c[i].pct >= 0 ? 0.5f : -0.5f)) + r->c[i].off;
  Box b = { v[0], v[1], v[2], v[3] }; return b;
}
/* Keep existing valid layout labels; truncate only at a UTF-8 character boundary. */
static void copyLabel(char* dst, size_t cap, const char* src) {
  if(!cap)return;
  size_t n=strlen(src);
  if(n>=cap){n=cap-1;while(n && ((unsigned char)src[n]&0xc0)==0x80)--n;}
  memcpy(dst,src,n);dst[n]=0;
}
static void splitBar(const char* v, char out[][48], int n, int cap) {
  char b[512]; snprintf(b, sizeof b, "%s", v);
  int i = 0; char* p = b;
  while (i < n && p) { char* q = strchr(p, '|'); if (q) *q = 0; trim(p);
                       copyLabel(out[i], (size_t)cap, p); i++; p = q ? q + 1 : NULL; }
}

static uint8_t* readFile(const char* path, long* n) {
  FILE* f = fopen(path, "rb"); if (!f) return NULL;
  fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
  if (len <= 0 || len > (1 << 20)) { fclose(f); return NULL; }
  uint8_t* b = (uint8_t*)malloc((size_t)len + 1);
  if (b && fread(b, 1, (size_t)len, f) != (size_t)len) { free(b); b = NULL; }
  fclose(f); if (b) { b[len] = 0; *n = len; } return b;
}

static int loadFont(void) {
  if (L.builtin) {
    for (int c = 0; c < 256; c++) {
      int last = -1;
      for (int y = 0; y < 8; y++) { uint8_t m = kMenuBuiltinFont[c * 8 + y]; L.font[c][y] = m;
        for (int x = 0; x < 8; x++) if ((m & (0x80 >> x)) && x > last) last = x; }
      L.adv[c] = (uint8_t)(last < 0 ? 4 : last + 1);
    }
    return 1;
  }
  char p[1200]; snprintf(p, sizeof p, "%s/fonte.png", L.dir);
  int w, h, np; uint8_t* idx = NULL; uint8_t pal[768];
  if (!CtPngReadIndexed(p, &w, &h, &idx, pal, &np) || w != 128 || h != 128) { free(idx); return 0; }
  for (int c = 0; c < 256; c++) {
    int cx = (c % 16) * 8, cy = (c / 16) * 8, last = -1;
    for (int y = 0; y < 8; y++) { uint8_t m = 0;
      for (int x = 0; x < 8; x++) if (idx[(size_t)(cy + y) * 128 + cx + x]) { m |= (uint8_t)(0x80 >> x); if (x > last) last = x; }
      L.font[c][y] = m; }
    L.adv[c] = (uint8_t)(last < 0 ? 4 : last + 1);         // proportional: the ink (the shadow is the air)
  }
  free(idx); return 1;
}
static void loadIcons(void) {
  if (L.builtin) {
    for (int i = 0; i < 6; i++) {
      const CtMenuBuiltinIcon* b = &kMenuBuiltinIcons[i];
      L.iconW[i] = b->w; L.iconH[i] = b->h; L.icon[i] = (uint8_t*)malloc((size_t)b->w * b->h);
      if (L.icon[i]) memcpy(L.icon[i], b->idx, (size_t)b->w * b->h);
      memcpy(L.iconPal[i], b->pal, 768);
    }
    return;
  }
  for (int i = 0; i < 6; i++) {
    char p[1200]; snprintf(p, sizeof p, "%s/icones/opcao%d.png", L.dir, i);
    int np; if (!CtPngReadIndexed(p, &L.iconW[i], &L.iconH[i], &L.icon[i], L.iconPal[i], &np)) L.icon[i] = NULL;
    if (L.icon[i] && (L.iconW[i] > 32 || L.iconH[i] > 32)) { free(L.icon[i]); L.icon[i] = NULL; }
  }
}

// The layout file (menus.txt of menus_amplos) is written in Portuguese. With the game in another language its words would
// show in Portuguese inside an otherwise English menu, so the known Portuguese words of the shipped layout are said in
// English there (exact match; a layout of anyone else's, or already in English, is left untouched).
static const char* const kPtEn[][2] = {
  {"Equipar","Equip"},{"Itens","Items"},{"Técnicas","Techs"},{"Ajustes","Config"},{"Grupo","Party"},{"Salvar","Save"},
  {"A: ver e trocar o equipamento","A: view and change equipment"},{"A: usar, mover e organizar","A: use, move and organize"},
  {"A: técnicas fora da batalha","A: techs outside battle"},{"A: som, velocidade e botões","A: sound, speed and buttons"},
  {"A: trocar quem está no grupo","A: change who is in the party"},{"A: salvar (só em ponto de salvar)","A: save (only at a save point)"},
  {"Nv","Lv"},{"PV","HP"},{"PM","MP"},
  {"Força","Power"},{"Vigor","Stamina"},{"Velocidade","Speed"},{"Magia","Magic"},{"Precisão","Hit"},{"Esquiva","Evade"},{"Def. mág.","M.Def."},
  {"Organizar","Organize"},{"Usar/Mover","Use/Move"},{"Tempo","Time"},{"Próx.","Next"},{"Descrição do item (texto do jogo)","Item description (game text)"}
};
static void ptToEn(char* label, size_t cap) {
  if (CtIdioma() == CT_IDIOMA_PT) return;
  for (size_t i = 0; i < sizeof kPtEn / sizeof kPtEn[0]; i++)
    if (!strcmp(label, kPtEn[i][0])) { snprintf(label, cap, "%s", kPtEn[i][1]); return; }
}
static const char* ptEn(const char* pt) {
  if (CtIdioma() == CT_IDIOMA_PT) return pt;
  for (size_t i = 0; i < sizeof kPtEn / sizeof kPtEn[0]; i++) if (!strcmp(pt, kPtEn[i][0])) return kPtEn[i][1];
  return pt;
}

static int loadLayout(void) {
  char p[1200]; snprintf(p, sizeof p, "%s/menus.txt", L.dir);
  long n = 0; uint8_t* txt = NULL;
  if (L.builtin) { n = (long)strlen(kMenuBuiltinTxt); txt = (uint8_t*)malloc((size_t)n + 1); if (txt) memcpy(txt, kMenuBuiltinTxt, (size_t)n + 1); }
  else txt = readFile(p, &n);
  if (!txt) { fprintf(stderr, "menus_amplos: sem %s\n", p); return 0; }
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
  CtTeSha256(txt,(size_t)n,L.loadedText);
#endif
  unsigned colors = 0;
  L.painelAlfa = -1; L.nArco = 0;
  int versao = 0;
  char sec[32] = "";
  for (char* line = (char*)txt; line && *line; ) {       // (by hand: the values below use strtok)
    char* nl = strchr(line, '\n'); if (nl) *nl = 0;
    char l[600]; if(strlen(line)>=sizeof l){free(txt);return 0;} strcpy(l,line); line = nl ? nl + 1 : NULL;
    char* hash = strchr(l, '#'); if (hash && (hash == l || hash[-1] == ' ' || hash[-1] == '\t')) *hash = 0;   // comments
    trim(l); if (!l[0] || l[0] == ';') continue;
    if (l[0] == '[') { char* e = strchr(l, ']'); if (e) { *e = 0; if(strlen(l+1)>=sizeof sec){free(txt);return 0;} copyLabel(sec,sizeof sec,l+1); } continue; }
    char* eq = strchr(l, '='); if (!eq) continue;
    *eq = 0; char k[64], v[512]; trim(l); trim(eq+1);
    if(strlen(l)>=sizeof k||strlen(eq+1)>=sizeof v){free(txt);return 0;} strcpy(k,l); strcpy(v,eq+1);
    if (!strcmp(sec, "geral")) { if (!strcmp(k, "versao")) { if (strcmp(v, "1")) { free(txt); return 0; } versao = 1; }
      if (!strcmp(k, "painel_alfa")) { char* e; errno = 0; long a = strtol(v, &e, 10); if (e == v || *e || errno || a < 0 || a > 255) { free(txt); return 0; } L.painelAlfa = (int)a; } }
    else if (!strcmp(sec, "cores")) {
      if (!strcmp(k, "arco")) { char b[512]; snprintf(b, sizeof b, "%s", v);
        for (char* t = strtok(b, ","); t && L.nArco < 8; t = strtok(NULL, ",")) if (hexCor(t, L.arco[L.nArco])) L.nArco++; }
      else for (int i = 0; i < C_N; i++) if (!strcmp(k, kCorNome[i])) { if ((colors & (1u << i)) || !hexCor(v, L.cor[i])) { free(txt); return 0; } colors |= 1u << i; }
    }
    else if (!strcmp(sec, "principal")) {
      if (!strcmp(k, "opcoes")) L.opcoes = parseRect(v);
      else if (!strcmp(k, "grupo")) L.grupo = parseRect(v);
      else if (!strcmp(k, "previa")) L.previa = parseRect(v);
      else if (!strcmp(k, "tempo")) L.tempo = parseRect(v);
      else if (!strcmp(k, "rotulos")) splitBar(v, L.rotulo, 6, 48);
      else if (!strcmp(k, "dicas")) { char t[6][48]; memset(t, 0, sizeof t); (void)t;
        char b[600]; snprintf(b, sizeof b, "%s", v); int i = 0; char* q = b;
        while (i < 6 && q) { char* bar = strchr(q, '|'); if (bar) *bar = 0; copyLabel(L.dica[i], sizeof L.dica[i], q); trim(L.dica[i]); i++; q = bar ? bar + 1 : NULL; } }
      else if (!strcmp(k, "grupo_rotulos")) { char t[3][48]; memset(t, 0, sizeof t); splitBar(v, t, 3, 48);
        copyLabel(L.nv,sizeof L.nv,t[0]); copyLabel(L.pv,sizeof L.pv,t[1]); copyLabel(L.pm,sizeof L.pm,t[2]); }
      else if (!strcmp(k, "atributos")) { char t[7][48]; memset(t, 0, sizeof t); splitBar(v, t, 7, 48);
        for (int i = 0; i < 7; i++) copyLabel(L.atrib[i],sizeof L.atrib[i],t[i]); }
    }
    else if (!strcmp(sec, "itens")) {
      if (!strcmp(k, "grupo")) L.iGrupo = parseRect(v);
      else if (!strcmp(k, "lista")) L.iLista = parseRect(v);
      else if (!strcmp(k, "descricao")) L.iDesc = parseRect(v);
    }
  }
  free(txt);
  if (colors != ((1u << C_N) - 1) || L.painelAlfa < 0 || !L.nv[0] || !L.pv[0] || !L.pm[0]) return 0;
  for (int i = 0; i < 6; i++) if (!L.rotulo[i][0]) return 0;
  for (int i = 0; i < 7; i++) if (!L.atrib[i][0]) return 0;
  for (int i = 0; i < 6; i++) { ptToEn(L.rotulo[i], sizeof L.rotulo[i]); ptToEn(L.dica[i], sizeof L.dica[i]); }
  for (int i = 0; i < 7; i++) ptToEn(L.atrib[i], sizeof L.atrib[i]);
  ptToEn(L.nv, sizeof L.nv); ptToEn(L.pv, sizeof L.pv); ptToEn(L.pm, sizeof L.pm);
  if (versao != 1) { fprintf(stderr, "menus_amplos: versao %d (este motor entende 1)\n", versao); return 0; }
  if (!L.opcoes.ok || !L.grupo.ok || !L.previa.ok || !L.tempo.ok || !L.iGrupo.ok || !L.iLista.ok || !L.iDesc.ok) {
    fprintf(stderr, "menus_amplos: menus.txt sem algum retangulo\n"); return 0; }
  if (!L.nArco) { memcpy(L.arco[0], L.cor[C_BORDA], 3); L.nArco = 1; }
  if (!loadFont()) { fprintf(stderr, "menus_amplos: fonte.png ilegivel (128x128 indexada)\n"); return 0; }
  loadIcons();
  return 1;
}

void CtMenuWideSetDir(const char* dir) {
  for (int i = 0; i < 6; i++) free(L.icon[i]);
  memset(&L, 0, sizeof L);
  if (dir && *dir && strlen(dir) < sizeof L.dir) memcpy(L.dir, dir, strlen(dir)+1);
}
int CtMenuWideReady(void) {
  if (!L.tried) { L.tried = 1; L.ready = (L.dir[0] || L.builtin) && loadLayout(); }
  return L.ready;
}
void CtMenuWideUseBuiltin(int on) {   // the layout built into the engine, when no mod folder is set
  if (L.dir[0] || L.tried) return;
  L.builtin = on ? 1 : 0;
}
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Only loaded resources: no call to the lazy loader or filesystem. Hash text
 * as read before parsing (including comments), and the actual decoded art. */
int CtMenuWideResourceDigest(uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  uint8_t b[12+32+32+32+6*76]={0};memcpy(b,"TRSMNU01",8);
  if(!L.dir[0]&&!L.builtin){CtTeSha256(b,12,out);return 1;}
  if(!L.tried||!L.ready)return 0;
  CtTeStatePut32(b+8,1);memcpy(b+12,L.loadedText,32);
  CtTeSha256(&L.font[0][0],sizeof L.font,b+44);CtTeSha256(L.adv,sizeof L.adv,b+76);
  for(int i=0;i<6;i++){
    uint8_t* e=b+108+76*i;if(!L.icon[i])continue;
    if(L.iconW[i]<1||L.iconW[i]>32||L.iconH[i]<1||L.iconH[i]>32)return 0;
    CtTeStatePut32(e,1);CtTeStatePut32(e+4,(uint32_t)L.iconW[i]);CtTeStatePut32(e+8,(uint32_t)L.iconH[i]);
    CtTeSha256(L.icon[i],(size_t)L.iconW[i]*L.iconH[i],e+12);CtTeSha256(L.iconPal[i],sizeof L.iconPal[i],e+44);
  }
  CtTeSha256(b,sizeof b,out);return 1;
}
#endif
static int geometryOK(int W) {
  const Rect* rs[] = {&L.opcoes,&L.grupo,&L.previa,&L.tempo,&L.iGrupo,&L.iLista,&L.iDesc};
  for (unsigned i = 0; i < sizeof rs / sizeof rs[0]; i++) {
    Box b = boxOf(rs[i], W);
    if (b.x0 < 0 || b.y0 < 0 || b.x1 > W || b.y1 > WH || b.x1-b.x0 < 6 || b.y1-b.y0 < 6) return 0;
  }
  return 1;
}
// The Rebirth pages need no layout of a mod, and in a picture of 256 columns they take a 4:3 one of square pixels.
enum { RB_W43 = 298 };
// (since the Time Egg and the Abalone have pages of their own too -- menu_wide_temas.h -- this is every theme but the Madreperola)
static int rbTheme(void) { const char t = CtTeUiTema(); return CtUiOn() && (t == 'R' || t == 'E' || t == 'A'); }
int CtMenuWideFill(int w) {
  if (w <= 0 || !CtUiOn() || CtTeUiTema() != 'R') return w;
  const int janela = (CtTeUiJanela() * WH + 500) / 1000 & ~1, cheia = janela > WMAXW ? WMAXW : janela;
  return cheia > w ? cheia : w;
}
int CtMenuWideWidth(int hostW) {
  if (rbTheme()) return hostW <= 256 ? RB_W43 : hostW <= WMAXW ? hostW : 0;
  return hostW >= 256 && hostW <= WMAXW && CtMenuWideReady() && geometryOK(hostW) ? hostW : 0;
}

// ---------------------------------------------------------------- drawing
static int gW;   // the picture's width this frame
// DEV09 interface Abalone (TRS_UI_ABALONE=1, frente M): the panels, the letters, the cursors and the bars become TUI1
// records (ct_ui_m.h) instead of pixels; the background is the key colour, the icons and sprites stay in the picture.
static int gUi;
static int uiCol(const uint8_t* c) {
  return c == L.cor[C_OURO] || c == L.cor[C_USAVEL] ? CT_UI_C_HIGHLIGHT : c == L.cor[C_FRACO] ? CT_UI_C_DIM : CT_UI_C_NORMAL;
}
static void uiUtf8(const uint8_t* t, int n, char* out, int cap) {   // Latin-1 -> UTF-8
  int w = 0;
  for (int i = 0; i < n && w < cap - 3; i++) {
    int c = t[i];
    if (c < 0x80) out[w++] = (char)c;
    else { out[w++] = (char)(0xC0 | (c >> 6)); out[w++] = (char)(0x80 | (c & 0x3F)); }
  }
  out[w] = 0;
}
// CT_MENU_VITRINE=1: the layout with stand-ins for everything of the game's (sprites, names, item texts, labels), so a
// picture of the layout can be shown outside the player's machine. Only the picture changes, as with the mod itself.
static int vitrine(void) { return 0; }
static void px(uint8_t* fb, int x, int y, const uint8_t* c) {
  if (x < 0 || y < 0 || x >= gW || y >= WH) return;
  memcpy(fb + ((size_t)y * gW + x) * 3, c, 3);
}
static void pxA(uint8_t* fb, int x, int y, const uint8_t* c, int a) {
  if (x < 0 || y < 0 || x >= gW || y >= WH) return;
  uint8_t* d = fb + ((size_t)y * gW + x) * 3;
  for (int i = 0; i < 3; i++) d[i] = (uint8_t)((c[i] * a + d[i] * (255 - a)) / 255);
}
static void fillA(uint8_t* fb, int x0, int y0, int x1, int y1, const uint8_t* c, int a) {
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) pxA(fb, x, y, c, a);
}
static void mix(const uint8_t* a, const uint8_t* b, int t, int n, uint8_t* out) {   // a..b at t/n
  for (int i = 0; i < 3; i++) out[i] = (uint8_t)(a[i] + (b[i] - a[i]) * t / (n ? n : 1));
}
static void background(uint8_t* fb) {   // a diagonal blend of the two background colours
  if (gUi) { static const uint8_t k[3] = { CT_UI_KEY_R, CT_UI_KEY_G, CT_UI_KEY_B };
    for (int y = 0; y < WH; y++) for (int x = 0; x < gW; x++) px(fb, x, y, k); return; }
  int n = gW + WH;
  for (int y = 0; y < WH; y++) for (int x = 0; x < gW; x++) { uint8_t c[3]; mix(L.cor[C_FUNDO1], L.cor[C_FUNDO2], x + y, n, c); px(fb, x, y, c); }
}
static void arcoAt(int t, int n, uint8_t* out) {   // the rainbow at t/n along a closed path
  if (L.nArco == 1) { memcpy(out, L.arco[0], 3); return; }
  int seg = L.nArco; long p = (long)t * seg * 256 / (n ? n : 1); int i = (int)(p >> 8) % seg, f = (int)(p & 255);
  mix(L.arco[i], L.arco[(i + 1) % seg], f, 256, out);
}
// A panel: the fill over the background, a 1-pixel border, the corners cut. rainbow = a 2-pixel rainbow border.
static void panel(uint8_t* fb, Box b, int rainbow, int strong) {
  int w = b.x1 - b.x0, h = b.y1 - b.y0; if (w < 6 || h < 6) return;
  if (gUi) { CtUiMPanel(b.x0, b.y0, w, h, CT_UI_P_MENU); if (rainbow || strong) CtUiMPanel(b.x0, b.y0, w, h, CT_UI_P_SELECT); return; }
  if (CtAbaloneEnabled(getenv("CT_UI_MOD"),getenv("CT_UI_PROFILE"))) {
    for (int y=0;y<h;y++) for (int x=0;x<w;x++) {
      uint8_t rgb[3]; int a=CtAbalonePixel(rgb,x,y,w,h);
      if (a) pxA(fb,b.x0+x,b.y0+y,rgb,a*255/100);
    }
    return;
  }
  for (int y = b.y0 + 1; y < b.y1 - 1; y++)
    for (int x = b.x0 + 1; x < b.x1 - 1; x++) {
      int cx = (x - b.x0 < 2 || b.x1 - 1 - x < 2), cy = (y - b.y0 < 2 || b.y1 - 1 - y < 2);
      if (cx && cy) continue;
      pxA(fb, x, y, L.cor[C_PAINEL], strong ? 255 : L.painelAlfa);
    }
  int per = 2 * (w + h), t = 0;
  for (int k = 0; k < (rainbow ? 2 : 1); k++) {
    int x0 = b.x0 + k, y0 = b.y0 + k, x1 = b.x1 - 1 - k, y1 = b.y1 - 1 - k; t = 0;
    for (int x = x0 + 2; x <= x1 - 2; x++, t++) { uint8_t c[3]; if (rainbow) arcoAt(t, per, c); else memcpy(c, L.cor[C_BORDA], 3); px(fb, x, y0, c); }
    for (int y = y0 + 2; y <= y1 - 2; y++, t++) { uint8_t c[3]; if (rainbow) arcoAt(t, per, c); else memcpy(c, L.cor[C_BORDA], 3); px(fb, x1, y, c); }
    for (int x = x1 - 2; x >= x0 + 2; x--, t++) { uint8_t c[3]; if (rainbow) arcoAt(t, per, c); else memcpy(c, L.cor[C_BORDA], 3); px(fb, x, y1, c); }
    for (int y = y1 - 2; y >= y0 + 2; y--, t++) { uint8_t c[3]; if (rainbow) arcoAt(t, per, c); else memcpy(c, L.cor[C_BORDA], 3); px(fb, x0, y, c); }
    uint8_t c[3]; if (rainbow) arcoAt(0, 1, c); else memcpy(c, L.cor[C_BORDA], 3);
    px(fb, x0 + 1, y0 + 1, c); px(fb, x1 - 1, y0 + 1, c); px(fb, x0 + 1, y1 - 1, c); px(fb, x1 - 1, y1 - 1, c);
  }
}

// Text. The layout's strings are UTF-8 (Latin-1 range); the game's are its decoded bytes: ASCII, and 80-9F the font
// tiles where the PT-BR mods draw accented letters (tools/menufont.py ORDEM), shown here as those letters.
static const char* kOrdem = "ãíçáÁéâÍúóÉôàêõÀÂÃÊÓÔÕÚÇ";
static int ordemLatin1(int i) {   // the i-th letter of kOrdem (UTF-8, all two-byte letters) as Latin-1
  const unsigned char* q = (const unsigned char*)kOrdem;
  for (int k = 0; q[0] && q[1]; k++, q += 2) if (k == i) return ((q[0] & 0x1F) << 6) | (q[1] & 0x3F);
  return '?';
}
static int toLatin1(const char* s, int game, uint8_t* out, int cap) {
  int n = 0; const unsigned char* p = (const unsigned char*)s;
  while (*p && n < cap) {
    int c = *p++;
    if (game && c >= 0x80 && c <= 0x9F) c = c - 0x80 < 24 ? ordemLatin1(c - 0x80) : '?';
    else if (!game && c >= 0xC0 && (c & 0xE0) == 0xC0 && *p) { c = ((c & 0x1F) << 6) | (*p++ & 0x3F); }
    else if (!game && c == 0xE2 && p[0] == 0x80 && p[1]) { c = p[1] == 0x9C || p[1] == 0x9D ? '"' : p[1] == 0x98 || p[1] == 0x99 ? '\'' : p[1] == 0xA6 ? '.' : '?'; p += 2; }
    else if (!game && c >= 0x80) { while ((*p & 0xC0) == 0x80) p++; c = '?'; }
    out[n++] = (uint8_t)(c > 255 ? '?' : c);
  }
  return n;
}
static int textW(const uint8_t* t, int n) { int w = 0; for (int i = 0; i < n; i++) w += t[i] == ' ' ? 4 : L.adv[t[i]]; return w; }
static int drawL1(uint8_t* fb, const uint8_t* t, int n, int x, int y, const uint8_t* col, int maxX) {
  int x0 = x;
  for (int i = 0; i < n; i++) {
    int c = t[i], a = c == ' ' ? 4 : L.adv[c];
    if (maxX > 0 && x + a > maxX) break;
    for (int yy = 0; yy < 8; yy++) { uint8_t m = L.font[c][yy];
      for (int xx = 0; xx < 8; xx++) if (m & (0x80 >> xx)) { px(fb, x + xx + 1, y + yy + 1, L.cor[C_SOMBRA]); } }
    for (int yy = 0; yy < 8; yy++) { uint8_t m = L.font[c][yy];
      for (int xx = 0; xx < 8; xx++) if (m & (0x80 >> xx)) px(fb, x + xx, y + yy, col); }
    x += a;
  }
  return x - x0;
}
static int txt(uint8_t* fb, const char* s, int game, int x, int y, const uint8_t* col, int maxX) {
  uint8_t t[160]; int n = toLatin1(s, game, t, (int)sizeof t);
  if (gUi) {   // one text record: the box as wide as the room it had (maxX) or as the text
    int w = textW(t, n); char u[400]; uiUtf8(t, n, u, (int)sizeof u);
    int cells = maxX > x ? (maxX - x) / 8 : (w + 7) / 8; if (cells < 1) cells = 1;
    if (n > 0) { CtUiMText(x, y, cells, CT_UI_S_MENU, uiCol(col), CT_UI_A_LEFT, u); CtUiMBreak(); }
    return maxX > 0 && x + w > maxX ? maxX - x : w;
  }
  return drawL1(fb, t, n, x, y, col, maxX);
}
static int txtWidth(const char* s, int game) { uint8_t t[160]; int n = toLatin1(s, game, t, (int)sizeof t); return textW(t, n); }
static void txtR(uint8_t* fb, const char* s, int game, int xRight, int y, const uint8_t* col) {
  if (gUi) {   // right-aligned in a box that ends at xRight
    uint8_t t[160]; int n = toLatin1(s, game, t, (int)sizeof t), cells = (textW(t, n) + 7) / 8; char u[400];
    uiUtf8(t, n, u, (int)sizeof u); if (cells < 1) cells = 1;
    if (n > 0) { CtUiMText(xRight - cells * 8, y, cells, CT_UI_S_MENU, uiCol(col), CT_UI_A_RIGHT, u); CtUiMBreak(); }
    return;
  }
  txt(fb, s, game, xRight - txtWidth(s, game), y, col, 0);
}
// What an item does, as far as the game has typed it: the whole line is translated first and the same share of it shows,
// in one size and place from the first letter to the last (cutting the game's own line left "Restores", in English, on
// the screen; and its quotes are codes of the proportional font, which the menu table read as other signs).
static void txtDesc(uint8_t* fb, const char* full, int n, int x, int y, const uint8_t* col, int maxX) {
  char u[400];
  if (!CtUiDescLine(full, n, u, (int)sizeof u)) return;
  if (gUi) { CtUiMTextLiteral(x, y, maxX > x ? (maxX - x) / 8 : 0, CT_UI_S_MENU, uiCol(col), CT_UI_A_LEFT, u); CtUiMBreak(); return; }
  txt(fb, u, 0, x, y, col, maxX);
}
// A label of the game's menu strings (menu.c CtMenuLabelRun: the codes A0-FE letters, 80-9F the PT-BR tiles), with the
// layout's text as the fallback.
static int gameLabel(const CtMenuHost* h, int id, int run, const char* fb_, char* out, int cap) {
  if (vitrine()) { snprintf(out, (size_t)cap, "%s", id == 0x0C ? ptEn(run ? "Organizar" : "Usar/Mover") : ptEn(run ? "G" : "Tempo")); return 0; }
  uint8_t b[48]; int n = CtMenuLabelRun(h, id, run, b, (int)sizeof b), w = 0;
  if (n <= 0) { snprintf(out, (size_t)cap, "%s", fb_); return 0; }
  for (int i = 0; i < n && w < cap - 1; i++) { int c = b[i];
    char ch = c >= 0xA0 && c <= 0xB9 ? (char)('A' + c - 0xA0) : c >= 0xBA && c <= 0xD3 ? (char)('a' + c - 0xBA)
            : c >= 0xD4 && c <= 0xDD ? (char)('0' + c - 0xD4) : c >= 0x80 && c <= 0x9F ? (char)c
            : c == 0xEF ? ' ' : c == 0xE8 ? '.' : c == 0xE3 ? ':' : c == 0xE0 ? '/' : c == 0xEB ? '-' : c == 0xE7 ? '\'' : '?';
    out[w++] = ch; }
  out[w] = 0; return 1;
}
// One glyph of the game's menu font (an item record's type icon), its four shades mapped on the layout's colours.
static void gameGlyph(const CtMenuHost* h, uint8_t* fb, int code, int x, int y) {
  if (!h->menuFont2bpp || code == 0xFF || code == 0xEF) return;
  if (gUi) { CtUiMBreak(); if (code >= 0x20 && code <= 0x2F && code != 0x2D) CtUiMIcon(x, y, code); else CtUiMGlyph(x, y, code, CT_UI_C_NORMAL);
    CtUiMBreak(); return; }
  const uint8_t* g = h->menuFont2bpp + (code & 0xFF) * 16;
  for (int yy = 0; yy < 8; yy++) { int b0 = g[yy * 2], b1 = g[yy * 2 + 1];
    for (int xx = 0; xx < 8; xx++) { int bit = 7 - xx, v = ((b0 >> bit) & 1) | (((b1 >> bit) & 1) << 1);
      if (v) px(fb, x + xx, y + yy, v == 1 ? L.cor[C_TEXTO] : v == 2 ? L.cor[C_FRACO] : L.cor[C_SOMBRA]); } }
}
// The list/ribbon icons of the layout: with TRS_UI_ICONES the new interfaces draw them as vectors (icon records, 16x16,
// the code per option below; gIconOn = the option under the cursor), otherwise the layout's own pixel icons.
static int gIconOn;
static int vecIcon(void) { return gUi && CtUiIconesNovos(); }
#define IC_OK(i) (vecIcon() || L.icon[i])
#define IC_W(i) (vecIcon() ? 16 : L.iconW[i])
#define IC_H(i) (vecIcon() ? 16 : L.iconH[i])
static void iconRec(int code, int x, int y) { CtUiMBreak(); CtUiMIcon(x, y, code); CtUiMBreak(); }
static void icon(uint8_t* fb, int i, int x, int y) {
  static const uint8_t kOpt[6] = { CT_UI_I_EQUIPAR, CT_UI_I_FITA + 1, CT_UI_I_FITA + 2, CT_UI_I_FITA + 3, CT_UI_I_GRUPO, CT_UI_I_FITA + 5 };
  if (i < 0 || i > 5) return;
  if (vecIcon()) { int c = kOpt[i]; if (gIconOn) c = c == CT_UI_I_GRUPO ? CT_UI_I_GRUPO_SEL : c + 8; iconRec(c, x, y); return; }
  if (!L.icon[i]) return;
  for (int yy = 0; yy < L.iconH[i]; yy++) for (int xx = 0; xx < L.iconW[i]; xx++) {
    int v = L.icon[i][yy * L.iconW[i] + xx]; if (v) px(fb, x + xx, y + yy, &L.iconPal[i][v * 3]); }
}
// A party member's field sprite (the blob the menu draws: [w][h] + RGBA), its feet at (cx, feet).
static void sprite(const CtMenuHost* h, uint8_t* fb, int charId, int cx, int feet) {
  if (vitrine()) {                                     // a stand-in: an outlined figure
    for (int j = 0; j < 30; j++) for (int i = 0; i < 16; i++) {
      int dx = i - 8, edge = (j == 0 || j == 29 || i == 0 || i == 15), head = j < 12 && dx * dx + (j - 6) * (j - 6) <= 25;
      if (head || (j >= 13 && (edge || (j == 13 && i > 2 && i < 13)))) px(fb, cx - 8 + i, feet - 30 + j, L.cor[C_FRACO]); }
    return; }
  // 1.1.0: with the new portraits asked for (TRS_UI_RETRATOS=1, interface Abalone) the member's own figure goes as a
  // character-art record in the same 24x42 box on the feet that menu.c's party sprites use; no sprite pixel is drawn.
  if (gUi && charId >= 0 && charId < 7 && CtUiRetratosNovos()) {
    CtUiMArte(cx - 12, feet - 40, 24, 42, CT_UI_ARTE_CORPO, charId, 0);
    return; }
  const uint8_t* s = (charId >= 0 && charId < 7) ? h->partySpr[charId] : NULL;
  if (!s) return;
  int w = s[0], hh = s[1]; const uint8_t* p = s + 2;
  for (int j = 0; j < hh; j++) for (int i = 0; i < w; i++) { const uint8_t* q = p + ((size_t)j * w + i) * 4;
    if (q[3]) px(fb, cx - w / 2 + i, feet - hh + j, q); }
}
static void bar(uint8_t* fb, int x, int y, int w, int v, int vmax, const uint8_t* c) {
  if (gUi) { CtUiMGauge(x, y, w, 4, v < 0 ? 0 : v, vmax < 0 ? 0 : vmax, c == L.cor[C_BARRA_PM] ? CT_UI_G_MP : CT_UI_G_HP); return; }
  fillA(fb, x, y, x + w, y + 4, L.cor[C_BARRA_FUNDO], 255);
  int f = vmax > 0 ? (int)((long)w * (v < 0 ? 0 : v > vmax ? vmax : v) / vmax) : 0;
  fillA(fb, x, y, x + f, y + 4, c, 255);
  fillA(fb, x, y, x + f, y + 1, L.cor[C_TEXTO], 90);   // a highlight line
}
static void marker(uint8_t* fb, int x, int y, const uint8_t* c) {   // the cursor: a small arrow pointing right
  if (gUi) { CtUiMCursor(x - 1, y - 4, CT_UI_K_ARROW); return; }
  for (int k = 0; k < 4; k++) for (int j = -k; j <= k; j++) px(fb, x + 3 - k, y + j, c);
  for (int j = -3; j <= 3; j++) px(fb, x - 1, y + j, c);
}

// `who`: the roster slot of each card (-1 = an empty card), NULL = the party's three. `hand` = 0 keeps the marked card without the arrow.
static void memberCards(const CtMenuHost* h, uint8_t* fb, Box b, const int who[3], int hiChar, int hiSlot, int hand) {
  int gap = 4, ch = (b.y1 - b.y0 - 2 * gap) / 3;
  for (int s = 0; s < 3; s++) {
    Box c = { b.x0, b.y0 + s * (ch + gap), b.x1, b.y0 + s * (ch + gap) + ch };
    CtMenuPanel p; int on = h->mem && (!who || who[s] >= 0) && CtMenuPanelData(h->mem, who ? who[s] : s, &p);
    int hi = on && (hiSlot == s || (hiSlot < 0 && hiChar >= 0 && p.charId == hiChar));
    panel(fb, c, hi, hi);
    if (!on) continue;
    int sx = c.x0 + 18;
    sprite(h, fb, p.charId, sx, c.y1 - 6);
    int tx = c.x0 + 38, right = c.x1 - 8, bw = right - tx - 52; if (bw < 20) bw = 20;
    char vn[16]; snprintf(vn, sizeof vn, "Membro %d", s + 1);
    // (interface Abalone: the Idioma table's labels, the same HP/MP the battle and the descriptions say)
    const char* lNv = gUi ? CtTextoSistema("menu.grupo.nivel", L.nv) : L.nv;
    const char* lPv = gUi ? CtTextoSistema("menu.grupo.hp", L.pv) : L.pv;
    const char* lPm = gUi ? CtTextoSistema("menu.grupo.mp", L.pm) : L.pm;
    char s1[32]; snprintf(s1, sizeof s1, "%s %d", lNv, p.lv); txtR(fb, s1, 0, right, c.y0 + 5, L.cor[C_FRACO]);
    txt(fb, vitrine() ? vn : p.name ? p.name : "", vitrine() ? 0 : 1, tx, c.y0 + 5, hi ? L.cor[C_OURO] : L.cor[C_TEXTO],
        right - txtWidth(s1, 0) - 3);
    int ry = c.y0 + 17, step = (c.y1 - 6 - ry) / 2; if (step < 10) step = 10;
    for (int k = 0; k < 2; k++) {
      int v = k ? p.mp : p.hp, vm = k ? p.mpMax : p.hpMax, y = ry + k * step;
      txt(fb, k ? lPm : lPv, 0, tx, y, L.cor[C_FRACO], 0);
      char nb[24]; snprintf(nb, sizeof nb, "%d/%d", v, vm); txtR(fb, nb, 0, right, y, L.cor[C_TEXTO]);
      bar(fb, tx + 18, y + 9, right - tx - 18, v, vm, k ? L.cor[C_BARRA_PM] : L.cor[C_BARRA_PV]);
      (void)bw;
    }
    if (hi && hiSlot >= 0 && hand) marker(fb, c.x0 - 2, (c.y0 + c.y1) / 2, L.cor[C_OURO]);
  }
}
static void partyCards(const CtMenuHost* h, uint8_t* fb, Box b, int hiChar, int hiSlot) { memberCards(h, fb, b, NULL, hiChar, hiSlot, 1); }
// One list row: the type glyph, the name (usable = the layout's colour), the category, the count.
static void itemRow(const CtMenuHost* h, uint8_t* fb, int id, int cnt, int x0, int x1, int y) {
  if (!id) return;
  char nm[32], cat[24], n[12];
  CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm);
  if (vitrine()) snprintf(nm, sizeof nm, "Item %02X", id);
  else if (h->rom && h->romLen > 0x0C0B5EL + 11L * id) gameGlyph(h, fb, h->rom[0x0C0B5EL + 11L * id], x0, y);
  txt(fb, nm, 1, x0 + 12, y, CtMenuItemUsable(id) ? L.cor[C_USAVEL] : L.cor[C_TEXTO], x1 - 90);
  snprintf(n, sizeof n, "%d", cnt); txtR(fb, n, 0, x1, y, L.cor[C_TEXTO]);
  if (vitrine()) txtR(fb, "Tipo", 0, x1 - 24, y, L.cor[C_FRACO]);
  else if (CtMenuItemCatName(h->rom, h->romLen, id, cat, sizeof cat)) txtR(fb, cat, 1, x1 - 24, y, L.cor[C_FRACO]);
}


// ---------------------------------------------------------------- the Y menu, list on the left (23/12)
// What the player asked for: the six options as a vertical list on the left, and on the right the place of the header
// (hint, clock, gold) over one card per party member (figure, name, level, EXP, equipped items, HP, MP) -- the same
// frame the other new interfaces use. Only the picture: the cursor, the options and the RAM are the game's. The
// colours are the interface's own (with the Abalone drawing, panels and text classes are painted by the host's theme).
// ---- the list-style Y menu (1.1.5): the reference's frame, the list at the left with a divider and an icon per option,
// the header (era, clock, gold) and one tall card per party member (portrait, name, level, class, equipment, HP, MP).
enum { KIND_FRAME = 6, KIND_DIVIDER = 7 };       // TUI1 panel kinds: the ornamented frame (corners, X) and a divider line
static void framePanel(uint8_t* fb, Box b) {
  if (gUi) { CtUiMPanel(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, KIND_FRAME); return; }
  panel(fb, b, 1, 0);
}
static void divider(uint8_t* fb, int x, int y, int w) {
  if (w < 2) return;
  if (gUi) { CtUiMPanel(x, y, w, 1, KIND_DIVIDER); return; }
  fillA(fb, x, y, x + w, y + 1, L.cor[C_BORDA], 110);
}
static void disc(uint8_t* fb, int cx, int cy, int r, const uint8_t* c) {
  for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) if (x * x + y * y <= r * r + r / 2) px(fb, cx + x, cy + y, c);
}
static void ring(uint8_t* fb, int cx, int cy, int r, const uint8_t* c) {
  for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) { int d = x * x + y * y; if (d <= r * r + r / 2 && d >= (r - 1) * (r - 1)) px(fb, cx + x, cy + y, c); }
}
// The two header icons keep their own warm colours (the picture's pixels, not the theme's), so they read on the light
// and on the dark interfaces alike.
static const uint8_t kIcOuro[3] = { 214, 168, 64 }, kIcRim[3] = { 96, 62, 20 }, kIcClock[3] = { 168, 122, 52 };
static void clockIcon(uint8_t* fb, int cx, int cy) {   // a small clock: ring, hour and minute hands
  ring(fb, cx, cy, 4, kIcClock); px(fb, cx, cy - 1, kIcClock); px(fb, cx, cy - 2, kIcClock); px(fb, cx + 1, cy, kIcClock); px(fb, cx + 2, cy, kIcClock);
}
static void coinIcon(uint8_t* fb, int cx, int cy) {    // a small coin: gold disc, darker rim and mark
  disc(fb, cx, cy, 4, kIcOuro); ring(fb, cx, cy, 4, kIcRim); px(fb, cx, cy - 1, kIcRim); px(fb, cx, cy, kIcRim); px(fb, cx, cy + 1, kIcRim);
}
// The character's class line (the reference's "Espadachim"); the game has none, so these words are the menu's own.
static const char* classeDe(int id) {
  const int pt = CtIdioma() == CT_IDIOMA_PT;
  static const char* const kPt[7] = { "Espadachim", "Curandeira", "Inventora", "Autômato", "Cavaleiro", "Guerreira", "Mago" };
  static const char* const kEn[7] = { "Swordsman", "Healer", "Inventor", "Automaton", "Knight", "Warrior", "Mage" };
  return id >= 0 && id < 7 ? (pt ? kPt[id] : kEn[id]) : "";
}
// EXP between this level and the next, from the ROM's level table (CC/2632). Needs the ROM image: without it 0 (the card
// then shows the EXP number; the bar waits for the importer to carry the table into the player's data).
static int expSpan(const CtMenuHost* h, int lv) {
  if (!h->rom || h->romLen < 0x0C2632L + 200 || lv < 1 || lv > 98) return 0;
  const uint8_t* t = h->rom + 0x0C2632L + lv * 2;
  return t[0] | (t[1] << 8);
}
static void equipSlots(const CtMenuHost* h, uint8_t* fb, int x0, int x1, int y, const int ids[4]) {
  const int bs = 17, gap = (x1 - x0 - 4 * bs) / 3 > 1 ? (x1 - x0 - 4 * bs) / 3 : 1;
  for (int k = 0; k < 4; k++) {
    Box bx = { x0 + k * (bs + gap), y, x0 + k * (bs + gap) + bs, y + bs };
    panel(fb, bx, 0, 0);
    int ic = ids[k] ? CtMenuItemIconCode(ids[k]) : 0;
    if (ic) gameGlyph(h, fb, ic, bx.x0 + (bs - 8) / 2, bx.y0 + (bs - 8) / 2);
  }
}
static void hpmpRows(const CtMenuHost* h, uint8_t* fb, const CtMenuPanel* p, int x0, int x1, int y, int step) {
  (void)h;
  const char* lPv = gUi ? CtTextoSistema("menu.grupo.hp", L.pv) : L.pv;
  const char* lPm = gUi ? CtTextoSistema("menu.grupo.mp", L.pm) : L.pm;
  char nb[24];
  for (int k = 0; k < 2; k++, y += step) {
    int v = k ? p->mp : p->hp, vm = k ? p->mpMax : p->hpMax;
    txt(fb, k ? lPm : lPv, 0, x0, y, L.cor[C_FRACO], 0);
    snprintf(nb, sizeof nb, "%d/%d", v, vm); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]);
    bar(fb, x0, y + 9, x1 - x0, v, vm, k ? L.cor[C_BARRA_PM] : L.cor[C_BARRA_PV]);
  }
}
static void portrait(const CtMenuHost* h, uint8_t* fb, int charId, Box b) {
  if (gUi && charId < 7 && CtUiRetratosNovos()) { CtUiMArte(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0, CT_UI_ARTE_ROSTO, charId, 0); return; }
  panel(fb, b, 0, 0);                                   // no new art: the game's own figure in a slot
  sprite(h, fb, charId, (b.x0 + b.x1) / 2, b.y1 - 6);
}
static void cardOcto(const CtMenuHost* h, uint8_t* fb, Box c, const CtMenuPanel* p, int lead) {
  panel(fb, c, 0, 0);
  const uint8_t* sh = h->mem + 0x2600 + (size_t)(p->charId & 7) * 0x50;
  int cw = c.x1 - c.x0, x0 = c.x0 + 5, x1 = c.x1 - 5;
  int ps = cw - 10 < 74 ? cw - 10 : 74;
  Box pb = { c.x0 + (cw - ps) / 2, c.y0 + 4, c.x0 + (cw - ps) / 2 + ps, c.y0 + 4 + ps };
  portrait(h, fb, p->charId, pb);
  int y = pb.y1 + 8;
  const char* lNv = gUi ? CtTextoSistema("menu.grupo.nivel", L.nv) : L.nv;
  char s1[32], nb[24]; snprintf(s1, sizeof s1, "%s %d", lNv, p->lv);
  int lw = txtWidth(s1, 0);
  txt(fb, p->name ? p->name : "", 1, x0, y, lead ? L.cor[C_OURO] : L.cor[C_TEXTO], x1 - lw - 3);
  txtR(fb, s1, 0, x1, y, L.cor[C_FRACO]);
  y += 11;
  txt(fb, classeDe(p->charId), 0, x0, y, L.cor[C_FRACO], x1);
  y += 11;
  int xp = sh[0x13] | (sh[0x14] << 8) | (sh[0x15] << 16), nx = sh[0x2B] | (sh[0x2C] << 8), span = expSpan(h, p->lv);
  txt(fb, "EXP", 0, x0, y, L.cor[C_FRACO], 0);
  if (span > 0 && nx <= span) bar(fb, x0 + 24, y + 3, x1 - x0 - 24, span - nx, span, L.cor[C_OURO]);
  else { snprintf(nb, sizeof nb, "%d", xp); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]); }
  y += 12;
  int ids[4] = { sh[0x29], sh[0x27], sh[0x28], sh[0x2A] };
  equipSlots(h, fb, x0, x1, y, ids);
  y += 17 + 5;
  hpmpRows(h, fb, p, x0, x1, y, 17);
}
// The 4:3 picture (256 wide): the list is narrower and each party member is a row (the portrait at the left; the name,
// level, class, HP and MP at the right); EXP and the equipment are in Equip there.
static void cardOctoRow(const CtMenuHost* h, uint8_t* fb, Box c, const CtMenuPanel* p, int lead) {
  panel(fb, c, 0, 0);
  int ps = c.y1 - c.y0 - 8;
  Box pb = { c.x0 + 4, c.y0 + 4, c.x0 + 4 + ps, c.y0 + 4 + ps };
  portrait(h, fb, p->charId, pb);
  int x0 = pb.x1 + 6, x1 = c.x1 - 6, y = c.y0 + 4;
  const char* lNv = gUi ? CtTextoSistema("menu.grupo.nivel", L.nv) : L.nv;
  char s1[32]; snprintf(s1, sizeof s1, "%s %d", lNv, p->lv);
  int lw = txtWidth(s1, 0);
  txt(fb, p->name ? p->name : "", 1, x0, y, lead ? L.cor[C_OURO] : L.cor[C_TEXTO], x1 - lw - 3);
  txtR(fb, s1, 0, x1, y, L.cor[C_FRACO]);
  y += 10;
  txt(fb, classeDe(p->charId), 0, x0, y, L.cor[C_FRACO], x1);
  y += 11;
  hpmpRows(h, fb, p, x0, x1, y, 14);
}
static void renderMainOcto(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int narrow = W < 320, pad = 9;
  int lead = h->mem ? (h->mem[0x2980] & 7) : 0;
  Box F = { 3, 3, W - 3, WH - 3 };
  framePanel(fb, F);
  int lw = narrow ? 64 : W * 21 / 100; if (!narrow) { if (lw < 78) lw = 78; if (lw > 92) lw = 92; }
  Box list = { F.x0 + pad, F.y0 + pad, F.x0 + pad + lw, F.y1 - pad };
  int rh = (list.y1 - list.y0) / 6;
  for (int i = 0; i < 6; i++) {
    int y = list.y0 + i * rh, on = i == s->opt;
    Box r = { list.x0, y + 1, list.x1, y + rh - 1 };
    if (on) panel(fb, r, 1, 1);
    int ih = IC_OK(i) ? IC_H(i) : 0, cy = y + rh / 2;
    gIconOn = on;
    if (IC_OK(i)) icon(fb, i, r.x0 + 7, cy - ih / 2);
    txt(fb, L.rotulo[i], 0, r.x0 + 7 + (IC_OK(i) ? IC_W(i) + 5 : 0), cy - 4, on ? L.cor[C_OURO] : L.cor[C_TEXTO], r.x1 - 3);
    if (on) marker(fb, r.x0 + 1, cy, L.cor[C_OURO]);
    if (i < 5) divider(fb, list.x0 + 4, y + rh, lw - 8);
  }
  // the header: the era at the left; the clock and the gold at the right (the frame's X button sits at the corner)
  int hx0 = list.x1 + 8, hx1 = F.x1 - pad - 22, hy = F.y0 + pad + 3;
  const uint8_t* m = h->mem;
  int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402];
  if (m[0x406]) { hh = 99; mm = 59; }
  int gold = m[0x2C53] | (m[0x2C54] << 8) | (m[0x2C55] << 16);
  char v[32], hm[16]; snprintf(v, sizeof v, "%d", gold); snprintf(hm, sizeof hm, "%02d:%02d", hh, mm);
  int xg = hx1 - 8 - txtWidth(v, 0); txt(fb, v, 0, xg, hy, L.cor[C_TEXTO], 0); coinIcon(fb, xg - 7, hy + 4);
  int xt = xg - 22 - txtWidth(hm, 0); txt(fb, hm, 0, xt, hy, L.cor[C_TEXTO], 0); clockIcon(fb, xt - 7, hy + 4);
  // (the host's letters are wider than this font's: the era is drawn only where it fits with a margin)
  if (s->era && *s->era && (!narrow || txtWidth(s->era, 0) * 13 / 10 <= xt - 14 - hx0)) txt(fb, s->era, 0, hx0, hy, L.cor[C_OURO], xt - 14);
  else if (!narrow && L.dica[s->opt][0]) txt(fb, L.dica[s->opt], 0, hx0, hy, L.cor[C_FRACO], xt - 14);
  int dy = F.y0 + pad + 17;
  divider(fb, hx0, dy, F.x1 - pad - hx0);
  // one card per party member
  int ax0 = hx0, ax1 = F.x1 - pad, gap = 5, cy0 = dy + 5, cy1 = F.y1 - pad;
  int cw = (ax1 - ax0 - 2 * gap) / 3, rowH = (cy1 - cy0 - 2 * gap) / 3;
  for (int k = 0; k < 3; k++) {
    CtMenuPanel p;
    Box c = narrow ? (Box){ ax0, cy0 + k * (rowH + gap), ax1, cy0 + k * (rowH + gap) + rowH }
                   : (Box){ ax0 + k * (cw + gap), cy0, ax0 + k * (cw + gap) + cw, cy1 };
    if (!CtMenuPanelData(h->mem, k, &p)) { panel(fb, c, 0, 0); continue; }
    if (narrow) cardOctoRow(h, fb, c, &p, p.charId == lead); else cardOcto(h, fb, c, &p, p.charId == lead);
  }
}

static void renderMain(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) { renderMainOcto(h, fb, W, s); }

// The Items screen's top bar in the list-style Y menu: the option's icon and name, the clock and the gold (no ribbon).
static void headerOcto(const CtMenuHost* h, uint8_t* fb, int W, int opt) {
  Box b = boxOf(&L.opcoes, W);
  panel(fb, b, 0, 0);
  int cy = (b.y0 + b.y1) / 2, x = b.x0 + 10;
  if (IC_OK(opt)) { gIconOn = 1; icon(fb, opt, x, cy - IC_H(opt) / 2); x += IC_W(opt) + 6; }
  txt(fb, L.rotulo[opt], 0, x, cy - 4, L.cor[C_OURO], b.x1 / 2);
  const uint8_t* m = h->mem;
  int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402];
  if (m[0x406]) { hh = 99; mm = 59; }
  int gold = m[0x2C53] | (m[0x2C54] << 8) | (m[0x2C55] << 16);
  char lt[48], lg[48], v[48], hm[16]; gameLabel(h, 0x02, 0, "TIME", lt, sizeof lt); gameLabel(h, 0x02, 1, "G", lg, sizeof lg);
  if (CtIdioma() == CT_IDIOMA_PT && !strcmp(lt, "TIME")) snprintf(lt, sizeof lt, "Tempo");
  int gw = txtWidth(lg, 1); snprintf(v, sizeof v, "%d", gold);
  int xg = b.x1 - 10 - gw; txt(fb, lg, 1, xg, cy - 4, L.cor[C_OURO], 0);
  int xn = xg - 5 - txtWidth(v, 0); txt(fb, v, 0, xn, cy - 4, L.cor[C_TEXTO], 0);
  snprintf(hm, sizeof hm, "%02d:%02d", hh, mm);
  int xt = xn - 18 - txtWidth(hm, 0); txt(fb, hm, 0, xt, cy - 4, L.cor[C_TEXTO], 0);
  txt(fb, lt, 1, xt - 4 - txtWidth(lt, 1), cy - 4, L.cor[C_FRACO], 0);
}

static void renderItem(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  headerOcto(h, fb, W, 1);
  int tgt = s->target && s->cell >= 0x0C && s->cell < 0x0F ? s->cell - 0x0C : -1;
  partyCards(h, fb, boxOf(&L.iGrupo, W), -1, tgt);
  Box b = boxOf(&L.iLista, W); panel(fb, b, 0, 0);
  // the header: the two actions of the game's own strings ("Use/Move", "Organize")
  char a0[48], a1[48]; gameLabel(h, 0x0C, 0, "Use/Move", a0, sizeof a0); gameLabel(h, 0x0C, 1, "Organize", a1, sizeof a1);
  int hx = b.x0 + 18, hy = b.y0 + 6;
  int w0 = txt(fb, a0, 1, hx, hy, s->cell == 0x0A ? L.cor[C_OURO] : L.cor[C_TEXTO], 0);
  int x1 = hx + w0 + 28; txt(fb, a1, 1, x1, hy, s->cell == 0x0B ? L.cor[C_OURO] : L.cor[C_TEXTO], 0);
  if (s->cell == 0x0A && !s->target) marker(fb, hx - 8, hy + 3, L.cor[C_OURO]);
  if (s->cell == 0x0B && !s->target) marker(fb, x1 - 8, hy + 3, L.cor[C_OURO]);
  if (!gUi) fillA(fb, b.x0 + 6, b.y0 + 18, b.x1 - 6, b.y0 + 19, L.cor[C_BORDA], 160);
  // ten rows: the game's window ($0416 .. +9), as tall as the panel allows
  int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
  int top = b.y0 + 23, rh = (b.y1 - 4 - top) / 10; if (rh < 10) rh = 10;
  int lx0 = b.x0 + 18, lx1 = b.x1 - 14;
  for (int r = 0; r < 10; r++) {
    int slot = s->scroll + r, y = top + r * rh;
    if (slot < 0 || slot >= 0xF2) continue;
    if (r == s->cell && !s->target) {
      if (gUi) CtUiMPanel(b.x0 + 4, y - 2, b.x1 - 10 - (b.x0 + 4), rh, CT_UI_P_SELECT);
      else fillA(fb, b.x0 + 4, y - 2, b.x1 - 10, y + rh - 2, L.cor[C_BORDA], 70);
    }
    itemRow(h, fb, ids[slot], cnts[slot], lx0, lx1, y + (rh - 8) / 2 - 1);
    if (slot == s->picked && s->pickBlink) marker(fb, b.x0 + 8, y + rh / 2 - 2, L.cor[C_FRACO]);
    if (r == s->cell && !s->target) marker(fb, b.x0 + 8, y + rh / 2 - 2, L.cor[C_OURO]);
  }
  // the scroll bar: where the window is in the 242 slots
  { int ty0 = top, ty1 = top + 10 * rh, tx = b.x1 - 7, th = (ty1 - ty0) * 10 / 242; if (th < 6) th = 6;
    int ty = ty0 + (int)((long)(ty1 - ty0 - th) * (s->scroll < 0 ? 0 : s->scroll) / 232);
    fillA(fb, tx, ty0, tx + 2, ty1, L.cor[C_BARRA_FUNDO], 255);
    static const uint8_t ambar[3] = { 240, 184, 74 };   // Time Egg: the amber of its windows
    fillA(fb, tx, ty, tx + 2, ty + th, CtUiOn() && CtTeUiTema() == 'E' ? ambar : L.cor[C_BORDA], 255); }
  // the description: what the game has typed of it so far
  Box d = boxOf(&L.iDesc, W); panel(fb, d, 0, 0);
  char desc[64];
  if (vitrine() && s->descN > 0) txt(fb, ptEn("Descrição do item (texto do jogo)"), 0, d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_TEXTO], d.x1 - 8);
  else if (s->descN > 0 && CtMenuItemDescText(s->descId, desc, sizeof desc))
    txtDesc(fb, desc, s->descN, d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_TEXTO], d.x1 - 8);
}

// ---------------------------------------------------------------- the Rebirth arrangement (docs/REBIRTH_MENU.md)
// The same state in another layout, as records only (the host paints them). The panel kinds mean, on this screen:
// DIALOGUE the blue side band, COMMAND a silver list row, MESSAGE the footer, SELECT the row taken, BANNER a black tag
// (or, a few pixels wide, an option's bullet), MENU a glass panel; a square ATB gauge is the level's round badge.
int CtMenuWideRebirth(int hostW) { return rbTheme() && CtMenuWideWidth(hostW) > 0; }
static int rbNarrow(int W) { return W < 340; }   // the 4:3 picture: shorter lists, and the members one over the other
// This theme's own words are written here in Portuguese; with the game in English (no text table loaded and the engine's
// interface not in Portuguese) they come from this list, and so do the labels a layout file brings only in Portuguese.
static const char* const kRbEn[][2] = {
  { "menu.grupo.nivel", "Lv" },
  { "menu.grupo.hp", "HP" },
  { "menu.grupo.mp", "MP" },
  { "menu.rebirth.op.equipar", "Equip" },
  { "menu.rebirth.op.itens", "Items" },
  { "menu.rebirth.op.tecnicas", "Techs" },
  { "menu.rebirth.op.ajustes", "Settings" },
  { "menu.rebirth.op.grupo", "Party" },
  { "menu.rebirth.op.salvar", "Save" },
  { "menu.rebirth.op.equipar.d", "A: see and change equipment" },
  { "menu.rebirth.op.itens.d", "A: use, move and sort" },
  { "menu.rebirth.op.tecnicas.d", "A: techs outside battle" },
  { "menu.rebirth.op.ajustes.d", "A: sound, speed and buttons" },
  { "menu.rebirth.op.grupo.d", "A: change who is in the party" },
  { "menu.rebirth.op.salvar.d", "A: save (only at a save point)" },
  { "menu.rebirth.atributo.1", "Power" },
  { "menu.rebirth.atributo.2", "Stamina" },
  { "menu.rebirth.atributo.3", "Speed" },
  { "menu.rebirth.atributo.4", "Magic" },
  { "menu.rebirth.atributo.5", "Hit" },
  { "menu.rebirth.atributo.6", "Evade" },
  { "menu.rebirth.atributo.7", "Mag. def." },
  { "menu.rebirth.max", "MAX" },
  { "menu.rebirth.tempo", "Time" },
  { "menu.rebirth.titulo", "Main menu" },
  { "menu.rebirth.inventario", "Inventory" },
  { "menu.rebirth.atributos", "Stats" },
  { "menu.rebirth.arma", "Weapon" },
  { "menu.rebirth.elmo", "Helmet" },
  { "menu.rebirth.armadura", "Armor" },
  { "menu.rebirth.acessorio", "Accessory" },
  { "menu.rebirth.em_uso", "In use" },
  { "menu.rebirth.ataque", "Attack" },
  { "menu.rebirth.defesa", "Defense" },
  { "menu.rebirth.simples", "Single" },
  { "menu.rebirth.duplas", "Dual" },
  { "menu.rebirth.triplas", "Triple" },
  { "menu.rebirth.faltam", "Points needed:" },
  { "menu.rebirth.custo", "Cost" },
  { "menu.rebirth.trocar_com", "Choose who to swap with" },
  { "menu.rebirth.trocar", "Choose who changes places" },
  { "menu.rebirth.reserva", "Reserve" },
  { "menu.rebirth.no_grupo", "In the party" },
  { "menu.rebirth.carregar", "Load" },
  { "menu.rebirth.dica_carregar", "Choose the game to continue" },
  { "menu.rebirth.dica_salvar", "Choose where to save" },
  { "menu.rebirth.salvo", "Times saved:" },
  { "menu.rebirth.apagar", "Replace the saved game?" },
  { "menu.rebirth.loja", "Shop" },
  { "menu.rebirth.comprar", "Buy" },
  { "menu.rebirth.vender", "Sell" },
  { "menu.rebirth.equipar_grupo", "Equip the party" },
  { "menu.rebirth.nada_vender", "Nothing to sell" },
  { "menu.rebirth.dica_quantidade", "Left and right: 1   Up and down: 10" },
  { "menu.rebirth.dica_loja", "Down: equip the party" },
  { "menu.rebirth.dica_vender", "Choose what to sell" },
  { "menu.rebirth.dica_comprar", "Choose what to buy" },
  { "menu.rebirth.na_bolsa", "In the bag:" },
  { "menu.rebirth.equipados", "Equipped:" },
  { "menu.rebirth.vender_quantos", "Sell how many?" },
  { "menu.rebirth.comprar_quantos", "Buy how many?" },
  { "menu.rebirth.preco", "Price" },
  { "menu.rebirth.total", "Total" },
  { "menu.rebirth.fica_com", "You will have" },
  { "menu.rebirth.aj.som", "Sound" },
  { "menu.rebirth.aj.som.d", "Stereo for headphones or two speakers; mono for a single one." },
  { "menu.rebirth.aj.modo", "Battle mode" },
  { "menu.rebirth.aj.modo.d", "Active: the battle never stops. Wait: time stops while you choose in the lists." },
  { "menu.rebirth.aj.menu", "Remember menu option" },
  { "menu.rebirth.aj.menu.d", "The menu keeps the place where you left it." },
  { "menu.rebirth.aj.comando", "Remember battle command" },
  { "menu.rebirth.aj.comando.d", "In battle, each one starts on the last command they used." },
  { "menu.rebirth.aj.tecnica", "Remember tech and item" },
  { "menu.rebirth.aj.tecnica.d", "In battle, the lists open on the last choice." },
  { "menu.rebirth.aj.descricao", "Battle descriptions" },
  { "menu.rebirth.aj.descricao.d", "Shows what each tech and item does during battle." },
  { "menu.rebirth.aj.luta", "Battle speed" },
  { "menu.rebirth.aj.luta.d", "1 is the fastest, 8 the slowest." },
  { "menu.rebirth.aj.mensagem", "Message speed" },
  { "menu.rebirth.aj.mensagem.d", "Battle messages: 1 is the fastest, 8 the slowest." },
  { "menu.rebirth.aj.cor", "Window color" },
  { "menu.rebirth.aj.cor.d", "Window color of the original look. The Rebirth screens do not change." },
  { "menu.rebirth.aj.barra", "Time gauge" },
  { "menu.rebirth.aj.barra.d", "Style of the time gauge in battle, or none." },
  { "menu.rebirth.aj.controle", "Controls" },
  { "menu.rebirth.aj.controle.d", "The game's buttons or the ones you choose." },
  { "menu.rebirth.sim", "Yes" },
  { "menu.rebirth.nao", "No" },
  { "menu.rebirth.mono", "Mono" },
  { "menu.rebirth.estereo", "Stereo" },
  { "menu.rebirth.ativo", "Active" },
  { "menu.rebirth.espera", "Wait" },
  { "menu.rebirth.estilo", "Style" },
  { "menu.rebirth.nenhuma", "None" },
  { "menu.rebirth.pessoal", "Custom" },
  { "menu.rebirth.padrao", "Default" },
  { "menu.ajustes.botao.confirmar", "Confirm" },
  { "menu.ajustes.botao.cancelar", "Cancel" },
  { "menu.ajustes.botao.menu", "Menu" },
  { "menu.ajustes.botao.correr", "Run" },
  { "menu.ajustes.botao.mapa", "Map" },
  { "menu.ajustes.botao.teleporte", "Change party" },
  { "menu.rebirth.botoes", "Buttons" },
  { "menu.rebirth.dica_botoes", "Right: change the button   B: done" },
  { "menu.rebirth.dica_controle", "A: change the buttons   Left: default" },
  { "menu.rebirth.dica_ajustes", "Left and right: change   B: back" },
  { "menu.rebirth.dica_modo", "Up and down: choose   A: confirm" },
  { "menu.rebirth.nome", "Name" },
  { "menu.rebirth.espaco", "Sp." },
  { "menu.rebirth.dica_comecar", "Any button: start" },
  { "menu.rebirth.dica_nome", "A: enter the letter   B: erase   Start: confirm" },
};
static int rbEnglish(void) { return !CtTextoJogoAtivo() && CtIdioma() != CT_IDIOMA_PT; }
static const char* rbWord(const char* key, const char* pt) {
  if (rbEnglish()) for (size_t i = 0; i < sizeof kRbEn / sizeof *kRbEn; i++) if (!strcmp(kRbEn[i][0], key)) return kRbEn[i][1];
  return CtTextoSistema(key, pt);
}
static const char* const kRbOp[6] = { "equipar", "itens", "tecnicas", "ajustes", "grupo", "salvar" };
static const char* rbLabel(const char* form, const char* name, const char* loaded) {
  char k[48]; snprintf(k, sizeof k, form, name); return rbEnglish() ? rbWord(k, loaded) : loaded;
}
static const char* rbOption(int i) { return rbLabel("menu.rebirth.op.%s", kRbOp[i], L.rotulo[i]); }
// The option's description alone: the texts, shared with the other arrangements, open with the button ("A: ").
static const char* rbHint(int i) {
  static char d[sizeof L.dica[0] + 64]; const char* s = rbLabel("menu.rebirth.op.%s.d", kRbOp[i], L.dica[i]);
  if (strncmp(s, "A: ", 3)) return s;
  snprintf(d, sizeof d, "%s", s + 3); if (d[0] >= 'a' && d[0] <= 'z') d[0] = (char)(d[0] - 'a' + 'A');
  return d;
}
static const char* rbStat(int i) { const char n[2] = { (char)('1' + i), 0 }; return rbLabel("menu.rebirth.atributo.%s", n, L.atrib[i]); }
static void rbLabels(void) {   // the options' names, hints and stats, when no layout brought them
  static const char* const rk[6] = { "equipar", "itens", "tecnicas", "ajustes", "grupo", "salvar" };
  static const char* const rn[6] = { "Equipar", "Itens", "T\xC3\xA9" "cnicas", "Ajustes", "Grupo", "Salvar" };
  static const char* const dn[6] = { "A: ver e trocar o equipamento", "A: usar, mover e organizar", "A: t\xC3\xA9" "cnicas fora da batalha",
                                     "A: som, velocidade e bot\xC3\xB5" "es", "A: trocar quem est\xC3\xA1 no grupo", "A: salvar (s\xC3\xB3 em ponto de salvar)" };
  static const char* const an[7] = { "For\xC3\xA7" "a", "Vigor", "Velocidade", "Magia", "Precis\xC3\xA3o", "Esquiva", "Def. m\xC3\xA1g." };
  char k[48];
  if (L.ready || L.rotulo[0][0]) return;
  for (int i = 0; i < 6; i++) {
    snprintf(k, sizeof k, "menu.rebirth.op.%s", rk[i]); copyLabel(L.rotulo[i], sizeof L.rotulo[i], CtTextoSistema(k, rn[i]));
    snprintf(k, sizeof k, "menu.rebirth.op.%s.d", rk[i]); copyLabel(L.dica[i], sizeof L.dica[i], CtTextoSistema(k, dn[i]));
  }
  for (int i = 0; i < 7; i++) { snprintf(k, sizeof k, "menu.rebirth.atributo.%d", i + 1); copyLabel(L.atrib[i], sizeof L.atrib[i], CtTextoSistema(k, an[i])); }
  strcpy(L.nv, "Nv"); strcpy(L.pv, "PV"); strcpy(L.pm, "PM");
}
static void rbText(int x, int y, int w, int size, int col, int align, const char* u) {
  if (w >= 8) CtUiMText(align == CT_UI_A_RIGHT ? x + w - w / 8 * 8 : x, y, w / 8, size, col, align, u);
}
static void rbL1(int x, int y, int w, int size, int col, int align, const char* s, int game) {   // a game / layout string
  // Uma tradução do jogador (CtTextoJogo) chega em UTF-8, com bytes 0xC0+; o texto do ROM nunca os tem (mMapName só
  // emite ASCII e os códigos CT 0x80-0x9F). Então um nome traduzido vai pelo caminho UTF-8 (game=0), não o do ROM.
  if (game) for (const unsigned char* q = (const unsigned char*)s; *q; q++) if (*q >= 0xC0) { game = 0; break; }
  uint8_t t[160]; char u[400]; int n = toLatin1(s, game, t, (int)sizeof t); uiUtf8(t, n, u, (int)sizeof u);
  rbText(x, y, w, size, col, align, u);
}
// A line of the game's proportional font (descriptions, chapters, eras): its own codes for the quotes and the accents.
static void rbVwfUtf8(const char* s, char u[400]) {
  int n = 0;
  while (*s == ' ') s++;                                       // (the ROM's own centring)
  for (; *s && n < 392; s++) { char c[8]; int k = CtUiDecodeVwfCode((unsigned char)*s, c); memcpy(u + n, c, (size_t)k); n += k; }
  while (n && u[n - 1] == ' ') n--;
  u[n] = 0;
}
static void rbVwf(int x, int y, int w, int size, int col, int align, const char* s) {
  char u[400]; rbVwfUtf8(s, u); rbText(x, y, w, size, col, align, u);
}
// A sentence over as many lines as it needs (at most `rows`); returns the lines used. rbWrapLiteral: already translated.
static int rbWrapLiteral;
static int rbWrap(int x, int y, int w, int size, int pitch, int rows, int col, const char* s) {
  const int room = w * 20 / (size * 10); int n = 0;            // about half the size a letter
  while (*s && n < rows) {
    int k = 0, cut = 0, letters = 0; char u[160];
    for (; s[k] && k < 150 && letters <= room; k++) { if (s[k] == ' ') cut = k; if ((s[k] & 0xC0) != 0x80) letters++; }
    if (!s[k] && letters <= room) cut = k; else if (!cut) cut = k;
    memcpy(u, s, (size_t)cut); u[cut] = 0;
    if (rbWrapLiteral) CtUiMTextLiteral(x, y + n++ * pitch, w / 8, size, col, CT_UI_A_LEFT, u); else rbText(x, y + n++ * pitch, w, size, col, CT_UI_A_LEFT, u);
    s += cut; while (*s == ' ') s++;
  }
  return n;
}
// What the thing pointed at does, right of the lists: one line, two in the narrow picture.
// (`n` characters typed, -1 = all; the line is translated whole before it is cut or wrapped.)
static void rbDesc(int rx, int W, const char* s, int n) {
  const int two = rbNarrow(W); char u[400];
  CtUiMPanel(rx, 26, W - 6 - rx, two ? 23 : 13, CT_UI_P_MESSAGE);
  if (!CtUiDescLine(s, n, u, (int)sizeof u)) return;
  if (!two) { CtUiMTextLiteral(rx + 8, 29, (W - 16 - rx) / 8, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, u); return; }
  rbWrapLiteral = 1; rbWrap(rx + 6, 29, W - 14 - rx, 7, 10, 2, CT_UI_C_NORMAL, u); rbWrapLiteral = 0;
}
// The player's own pictures of the characters: the host says which it holds (TRS_UI_PERSONAGENS, a digit per charId) and
// draws them itself from an icon record: height << 8 | 0x80 | charId, the feet at (x, y).
static int rbPicture(int charId) {
  const char* v = getenv("TRS_UI_PERSONAGENS");
  return v && charId >= 0 && charId < 7 && strchr(v, '0' + charId) != NULL;
}
// The face at the right end of a member's row, fading into it: E000 | height << 4 | 8 on a pointed tag | charId (the host
// makes it as wide as tall, 28 at least). Returns its width, 0 without a face.
static int rbFace(int charId, int right, int y, int h, int tag) {
  const int w = h > 28 ? h : 28;
  if (!CtUiRosto(charId)) return 0;
  CtUiMIcon(right - w, y, 0xE000 | h << 4 | (tag ? 8 : 0) | charId);
  return w;
}
// A member's field sprite `k` times its size, the feet at (cx, feet).
static void rbSprite(const CtMenuHost* h, uint8_t* fb, int charId, int cx, int feet, int k) {
  const uint8_t* s = (charId >= 0 && charId < 7) ? h->partySpr[charId] : NULL;
  if (!s) return;
  int w = s[0], hh = s[1]; const uint8_t* p = s + 2;
  for (int j = 0; j < hh * k; j++) for (int i = 0; i < w * k; i++) { const uint8_t* q = p + ((size_t)(j / k) * w + i / k) * 4;
    if (q[3]) px(fb, cx - w * k / 2 + i, feet - hh * k + j, q); }
}
enum { RB_ICON = 0x60, RB_ICON_ON = 0x70 };   // the main list's icons, in its order; ON = the option taken
// The member's element as a seal of RB_SELO square, drawn by the host (0x78 lightning, water, fire, shadow): the
// character's own, as the game's plaque has it (menu.c mDetailArt, C2:A2C6). Robo and Ayla have none.
enum { RB_ICON_ELEM = 0x78, RB_ICON_TECH = 0x7C, RB_ICON_SETUP, RB_ICON_PARTY, RB_ICON_SAVE, RB_SELO = 10 };
static void rbElement(int charId, int x, int y) {
  static const int8_t of[7] = { 0, 1, 2, -1, 1, -1, 3 };
  if (charId >= 0 && charId < 7 && of[charId] >= 0) CtUiMIcon(x, y, RB_ICON_ELEM + of[charId]);
}
enum { RB_ICON_STAT = 0x50, RB_ICON_ATK = 0x57, RB_ICON_DEF, RB_ICON_TIME, RB_ICON_GOLD };   // 50-56: the seven stats, in the sheet's order
enum { RB_ICON_ITEM = 0x5B, RB_ICON_KEY, RB_ICON_USE, RB_ICON_SORT, RB_ICON_GEAR };   // a potion, a key; the Items page's two actions; Equip
// Panels only the Rebirth host knows: the beam of light behind the main list's option, the dial behind the title, the
// black disc an icon sits in, the blue disc of the action taken, a tag pointed at both ends, a name's fading band; a
// black disc with a thin ring, the arc of light through the discs of the pieces worn, a blue row.
enum { RB_BEAM = 10, RB_DIAL, RB_MEDAL, RB_DISC, RB_TAG, RB_NAME, RB_DISC_OFF, RB_ARC, RB_ROW, RB_KEY, RB_DOT, RB_DOT_ON, RB_TAB_ON };   // RB_TAB_ON: aba selecionada (host desenha a etiqueta hexagonal em azul)
enum { RB_STRIP = 6 };   // a row's dark strip, fading to the right (known to the Rebirth host only)
// Under a member: the level's medallion with the name, HP and MP beside it and, on the main page, the EXP below.
// A square ATB gauge is a medallion (its value the way to the next level); a MESSAGE panel one line high is the name's
// line, two lines high the line of the member pointed at.
static const uint8_t* rbSheets;   // the sheets the cards read, NULL = the game's own (the Save pages: the saved ones)
static void rbCard(const CtMenuHost* h, const CtMenuPanel* p, int l, int w, int y, int full, int on) {
  const uint8_t* sh = (rbSheets ? rbSheets : h->mem + 0x2600) + (size_t)(p->charId & 7) * 0x50;
  const int ring = w >= 76 ? 30 : w >= 64 ? 22 : 18, tx = l + ring + (w >= 76 ? 4 : 3), tw = l + w - tx, sz = w >= 76 ? 7 : 6;
  const int hp = y + 14, row = 11; char t[48];
  CtUiMPanel(tx - 3, y + 11, tw + 3, on ? 2 : 1, CT_UI_P_MESSAGE);
  if (on) CtUiMCursor(tx - 7, y + 7, CT_UI_K_ARROW);
  if (full) rbElement(p->charId, tx + 1, hp + 2 * row + 1);  // under the MP; a card with no EXP: over the medallion
  else rbElement(p->charId, l + (ring - RB_SELO) / 2, y + 2);
  rbL1(tx, y, tw, w >= 76 ? 10 : 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, p->name ? p->name : "", 1);
  int next = sh[0x2B] | sh[0x2C] << 8, need = 0; long at = 0x0C2632L + p->lv * 2;    // CC/2632: the level's EXP
  if (p->lv < 99 && h->rom && h->romLen > at + 1) need = CtRomByte(h->rom, 0x400000L, at) | CtRomByte(h->rom, 0x400000L, at + 1) << 8;
  CtUiMGauge(l, hp, ring, ring, need > next ? need - next : p->lv >= 99, need > 0 ? need : 1, CT_UI_G_ATB);
  snprintf(t, sizeof t, "%s", rbWord("menu.grupo.nivel", L.nv));
  if (!strcmp(t, "Nv")) snprintf(t, sizeof t, "N\xC3\xADvel");
  else if (!strcmp(t, "Lv")) snprintf(t, sizeof t, "Level");
  rbText(l + (ring - 16) / 2, hp + ring / 2 - (ring >= 30 ? 8 : 7), 16, ring >= 30 ? 5 : 4, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
  snprintf(t, sizeof t, "%d", p->lv);
  rbText(l + (ring - 16) / 2, hp + ring / 2 - 2, 16, ring >= 30 ? 10 : 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
  // The HP/MP strip hugs its numbers (the main page's look), so a wide card (Equip, Techniques) does not stretch the bar
  // across the whole width and over the figure. The name and the EXP run below still use the full width.
  const int off = w >= 76 ? 11 : w >= 60 ? 7 : 6, bw = tw < off + 43 ? tw : off + 43;
  for (int m = 0; m < 2; m++) {
    int v = m ? p->mp : p->hp, vm = m ? p->mpMax : p->hpMax, ry = hp + m * row, cx = tx + off;
    CtUiMPanel(tx - 1, ry, bw, row - 2, RB_STRIP);
    rbText(tx + (w >= 60 ? 2 : 0), ry + 1, 8, sz - 1, CT_UI_C_CYAN, CT_UI_A_LEFT, m ? rbWord("menu.grupo.mp", L.pm) : rbWord("menu.grupo.hp", L.pv));
    snprintf(t, sizeof t, "%d", v); rbText(cx, ry + 1, 16, sz, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
    snprintf(t, sizeof t, "/%d", vm); rbText(cx + 17, ry + 1, 16, sz, CT_UI_C_DIM, CT_UI_A_LEFT, t);
    CtUiMGauge(tx - 1, ry + row - 2, bw, 1, v < 0 ? 0 : v, vm < 0 ? 0 : vm, m ? CT_UI_G_MP : CT_UI_G_HP);
  }
  if (!full) return;
  // One run of text in three colours: a digit is about two thirds of the size wide, so each part starts where the last ends.
  int xp = sh[0x13] | sh[0x14] << 8 | sh[0x15] << 16, ey = hp + 2 * row + RB_SELO + 2, ez = w >= 76 ? 6 : 5, n = snprintf(t, sizeof t, "%d", xp);
  int x = l + 4 + (n * ez * 13 + 19) / 20;
  CtUiMPanel(l - 1, ey, w, 10, RB_STRIP);
  rbText(x - 32, ey + 2, 32, ez, CT_UI_C_NORMAL, CT_UI_A_RIGHT, t);
  if (p->lv < 99) n = snprintf(t, sizeof t, "/%d", xp + next);
  else { snprintf(t, sizeof t, "/%s", rbWord("menu.rebirth.max", "M\xC3\x81X")); n = 5; }
  rbText(x + 1, ey + 2, 32, ez, CT_UI_C_DIM, CT_UI_A_LEFT, t);
  if (w >= 60) rbText(x + 3 + (n * ez * 13 + 19) / 20, ey + 2, 16, ez, CT_UI_C_CYAN, CT_UI_A_LEFT, "EXP");
}
// The narrow picture's group: one over the other from y0 to the footer, each with a small picture beside the card.
enum { RB_PILHA = 47 };
static void rbStack(const CtMenuHost* h, uint8_t* fb, int x0, int x1, int y0, int i, const CtMenuPanel* p, int on) {
  const int y = y0 + i * RB_PILHA;
  if (rbPicture(p->charId)) CtUiMIcon(x0 + 14, y + 45, 45 << 8 | 0x80 | p->charId); else rbSprite(h, fb, p->charId, x0 + 14, y + 42, 1);
  rbCard(h, p, x0 + 30, x1 - x0 - 30, y, 0, on);
}
// The party standing side by side in x0..x1; `slot` = the member pointed at, -1 = none. In the narrow picture, but for the
// main page, it is a stack and `feet` is its top.
static void rbParty(const CtMenuHost* h, uint8_t* fb, int x0, int x1, int feet, int k, int slot, const CtMenuWideState* st) {
  CtMenuPanel p[3]; int id[3], n = 0, cw = (x1 - x0) / 3;
  for (int s = 0; s < 3; s++) if (h->mem && CtMenuPanelData(h->mem, s, &p[n])) id[n++] = s;
  for (int i = 0; i < n; i++) {
    int cx = x0 + (x1 - x0) * (2 * i + 1) / (2 * n);
    const int pic = rbPicture(p[i].charId), ph = k > 2 ? 142 : 104;   // the picture's whole square, feet to top
    const int on = id[i] == slot || (st->target && st->all), pile = rbNarrow(gW) && k < 3;
    if (pile) {}
    else if (pic) CtUiMIcon(cx, feet, (rbNarrow(gW) ? 122 : ph) << 8 | 0x80 | p[i].charId);
    else rbSprite(h, fb, p[i].charId, cx, feet, k);
    if (st->target && st->shown) { p[i].hp = st->shown[id[i]][0]; p[i].mp = st->shown[id[i]][1]; }
    int amt = st->target && st->popAmt ? st->popAmt[id[i]][st->popPool == 2] : -1;
    if (amt >= 0 && pile) { char a[12]; snprintf(a, sizeof a, "%d", amt); rbText(x1 - 40, feet + i * RB_PILHA, 40, 10, CT_UI_C_HIGHLIGHT, CT_UI_A_RIGHT, a); }
    else if (amt >= 0) { char a[12]; snprintf(a, sizeof a, "%d", amt); rbText(cx - 20, pic ? feet - 102 : feet - 40 * k - 14, 40, 12, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, a); }
    if (pile) rbStack(h, fb, x0, x1, feet, i, &p[i], on);
    else rbCard(h, &p[i], cx - cw / 2 + 2, cw - 4, feet + 5, k > 2, on);
  }
}
// The same, for members already looked up and with nobody pointed at.
static void rbGroup(const CtMenuHost* h, uint8_t* fb, int x0, int x1, int feet, int k, const CtMenuPanel* p, int n) {
  const int cw = (x1 - x0) / 3;
  for (int i = 0; i < n; i++) {
    int cx = x0 + (x1 - x0) * (2 * i + 1) / (2 * n);
    if (rbNarrow(gW)) { rbStack(h, fb, x0, x1, feet, i, &p[i], 0); continue; }
    if (rbPicture(p[i].charId)) CtUiMIcon(cx, feet, 104 << 8 | 0x80 | p[i].charId); else rbSprite(h, fb, p[i].charId, cx, feet, k);
    rbCard(h, &p[i], cx - cw / 2 + 2, cw - 4, feet + 5, 0, 0);
  }
}
static int rbFootW(int W) { return rbNarrow(W) ? W - 40 : W * 3 / 5; }
static void rbFooter(const CtMenuHost* h, int W, const char* hint) {   // the hint, then the clock and the gold
  CtUiMPanel(0, 198, rbFootW(W), 23, CT_UI_P_MESSAGE);
  if (hint && *hint) rbL1(12, 201, rbFootW(W) - 20, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, hint, 0);
  const uint8_t* m = h->mem; char lt[48], lg[48], v[128];
  int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402]; if (m[0x406]) { hh = 99; mm = 59; }
  gameLabel(h, 0x02, 0, "TIME", lt, sizeof lt); gameLabel(h, 0x02, 1, "G", lg, sizeof lg);
  if (!strncmp(lt, "TIME", 4)) snprintf(lt, sizeof lt, "%s", rbWord("menu.rebirth.tempo", "Tempo"));
  CtUiMIcon(12, 211, RB_ICON_TIME); CtUiMIcon(80, 211, RB_ICON_GOLD);
  snprintf(v, sizeof v, "%s  %02d:%02d", lt, hh, mm); rbL1(22, 211, 72, 7, CT_UI_C_DIM, CT_UI_A_LEFT, v, 1);
  snprintf(v, sizeof v, "%d %s", m[0x2C53] | (m[0x2C54] << 8) | (m[0x2C55] << 16), lg); rbL1(90, 211, 72, 7, CT_UI_C_DIM, CT_UI_A_LEFT, v, 1);
}
// A page's title: its icon in the medal, the name beside it.
static void rbTitle(int icon) { CtUiMPanel(8, 2, 18, 18, RB_MEDAL); CtUiMIcon(13, 7, icon); }
static void rebirthMain(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), sw = nar ? 100 : 118, sel = s->selChar >= 0 ? s->selChar : h->mem[0x2980] & 7;
  CtUiMPanel(0, 0, sw + 24, WH, CT_UI_P_DIALOGUE);
  CtUiMPanel(4, 5, 19, 18, RB_DIAL);                         // centred over the options' bullets
  rbText(8, 8, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.titulo", "Menu principal"));   // its first letter in the middle of the dial
  for (int i = 0; i < 6; i++) {
    int y = 27 + i * 12;
    if (i == s->opt) CtUiMPanel(0, y - 2, sw + 34, 11, RB_BEAM);   // (past the band, over the scene)
    CtUiMIcon(9, y - 1, (i == s->opt ? RB_ICON_ON : RB_ICON) + i);
    rbL1(24, y, sw - 24, 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(i), 0);
  }
  if (s->opt <= 1) {                                         // what the option shows before it is opened
    CtUiMPanel(0, 115, 88, 11, CT_UI_P_BANNER);                // (from the edge of the window)
    const char* who = NULL; CtMenuPanel p;
    for (int k = 0; k < 3 && s->opt == 0; k++) if (CtMenuPanelData(h->mem, k, &p) && p.charId == sel) who = p.name;
    if (who) rbL1(12, 117, 64, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, who, 1);
    else rbL1(12, 117, 64, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, rbOption(s->opt), 0);
    CtUiMPanel(6, 128, sw - 8, 67, CT_UI_P_MENU);
    if (s->opt == 0) {
      const uint8_t* sh = h->mem + 0x2600 + (size_t)(sel & 7) * 0x50;
      for (int i = 0; i < 7; i++) {
        char v[8]; snprintf(v, sizeof v, "%d", sh[0x36 + i]);
        if (i) CtUiMPanel(10, 130 + i * 9, sw - 16, 1, RB_STRIP);
        CtUiMIcon(12, 130 + i * 9, RB_ICON_STAT + i);
        rbL1(23, 131 + i * 9, 64, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbStat(i), 0);
        rbText(sw - 32, 131 + i * 9, 24, 7, CT_UI_C_NORMAL, CT_UI_A_RIGHT, v);
      }
    } else {
      int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
      for (int r = 0; r < 7 && s->scroll + r < 0xF2; r++) {
        int id = ids[s->scroll + r]; char nm[32], v[12]; if (!id) continue;
        CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm); snprintf(v, sizeof v, "%d", cnts[s->scroll + r]);
        if (r) CtUiMPanel(10, 130 + r * 9, sw - 16, 1, RB_STRIP);
        rbL1(13, 131 + r * 9, 72, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, nm, 1);
        rbText(sw - 32, 131 + r * 9, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, v);
      }
    }
  }
  int slot = -1; CtMenuPanel p;
  for (int k = 0; k < 3 && s->opt == 0; k++) if (CtMenuPanelData(h->mem, k, &p) && p.charId == sel) slot = k;
  rbParty(h, fb, sw + (nar ? 8 : 18), W - (nar ? 4 : 6), 134, 3, slot, s);
  rbFooter(h, W, rbHint(s->opt));
}
// What an item is, for its row's icon: the game's own type glyph for the gear, a key or a potion for the rest.
static int rbItemIcon(const CtMenuHost* h, int id) {
  const long rec = 0x0C0B5EL + 11L * id; char cat[24];
  const int code = h->rom && h->romLen > rec ? CtRomByte(h->rom, 0x400000L, rec) : 0;
  if (code >= 0x20 && code <= 0x2F && code != 0x2D && code != 0x2E) return code;
  return CtMenuItemCatName(h->rom, h->romLen, id, cat, sizeof cat) && strstr(cat, "KEY") ? RB_ICON_KEY : RB_ICON_ITEM;
}
static void rebirthItem(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), lw = nar ? 152 : 182, rx = lw + (nar ? 14 : 18), tab = (lw - 6) / 2;
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  CtUiMPanel(8, 2, 18, 18, RB_MEDAL); CtUiMIcon(13, 7, RB_ICON_ITEM);
  rbText(30, 5, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.inventario", "Invent\xC3\xA1rio"));
  for (int k = 0; k < 2; k++) {                              // the game's two actions
    char a[48]; gameLabel(h, 0x0C, k, k ? "Organize" : "Use/Move", a, sizeof a);
    int x = 11 + k * tab, on = s->cell == 0x0A + k && !s->target;
    if (on) CtUiMPanel(x, 24, 12, 12, RB_DISC);
    CtUiMIcon(x + 2, 26, RB_ICON_USE + k);
    rbL1(x + 16, 26, tab - 18, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, a, 1);
  }
  int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
  const int top = 51, rh = 14;
  CtUiMPanel(8, 37, lw - 2, top + 10 * rh + 2 - 37, CT_UI_P_MENU);
  CtUiMPanel(14, 39, lw - 20, 10, RB_TAG);
  rbL1(24, 41, lw - 40, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_CENTER, rbOption(1), 0);
  for (int r = 0; r < 10; r++) {
    int slot = s->scroll + r, y = top + r * rh, on = r == s->cell && !s->target;
    if (slot < 0 || slot >= 0xF2) continue;
    if (on) CtUiMPanel(11, y, lw - 14, rh - 1, CT_UI_P_SELECT);
    else if (ids[slot]) CtUiMPanel(11, y, lw - 14, rh - 1, CT_UI_P_COMMAND);
    if (on) CtUiMCursor(6, y + 2, CT_UI_K_ARROW);
    if (slot == s->picked && s->pickBlink) CtUiMCursor(10, y + 2, CT_UI_K_ARROW);
    if (!ids[slot]) continue;
    char nm[32], v[12];
    CtMenuItemName(h->rom, h->romLen, ids[slot], nm, sizeof nm);
    CtUiMIcon(17, y + 2, rbItemIcon(h, ids[slot]));
    // dim = not usable from this menu, as the game's own colours say
    rbL1(29, y + 2, 112, 8, CtMenuItemUsable(ids[slot]) ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, nm, 1);
    snprintf(v, sizeof v, "%d", cnts[slot]); rbText(lw - 32, y + 2, 24, 8, CT_UI_C_CYAN, CT_UI_A_RIGHT, v);
  }
  { int h0 = 10 * rh - 1, th = h0 * 10 / 242 < 6 ? 6 : h0 * 10 / 242, ty = top + (h0 - th) * (s->scroll < 0 ? 0 : s->scroll) / 232;
    static const uint8_t trilho[3] = { 0x12, 0x20, 0x34 }, dedo[3] = { 0x8F, 0xE6, 0xF5 };
    fillA(fb, lw + 1, top, lw + 3, top + h0, trilho, 255); fillA(fb, lw + 1, ty, lw + 3, ty + th, dedo, 255); }
  // the item pointed at, and what the game has typed of its description so far
  char desc[64], nm[32];
  if (s->descN > 0 && CtMenuItemDescText(s->descId, desc, sizeof desc)) {
    CtMenuItemName(h->rom, h->romLen, s->descId, nm, sizeof nm);
    CtUiMPanel(rx + 10, 9, W - 16 - rx, 14, RB_NAME);
    CtUiMPanel(rx, 7, 18, 18, RB_MEDAL); CtUiMIcon(rx + 5, 12, rbItemIcon(h, s->descId));
    rbL1(rx + 22, 11, nar ? 88 : 112, 10, CT_UI_C_NORMAL, CT_UI_A_LEFT, nm, 1);
    rbDesc(rx, W, desc, s->descN);
  }
  rbParty(h, fb, rx - 4, W - 6, nar ? 54 : 142, 2, s->target && s->cell >= 0x0C && s->cell < 0x0F ? s->cell - 0x0C : -1, s);
  rbFooter(h, W, rbHint(1));
}

// ---- Equip and Tech ----
static const uint8_t kGear[4] = { 0x29, 0x27, 0x28, 0x2A };   // the sheet's gear bytes: weapon, helmet, armour, accessory
static int rbPanelOf(const CtMenuHost* h, int charId, CtMenuPanel* p) {
  for (int k = 0; k < 9; k++) if (!(h->mem[0x2980 + k] & 0x80) && CtMenuPanelData(h->mem, k, p) && p->charId == charId) return 1;
  return 0;
}
// A gear piece on its row: the game's type glyph and the name.
static void rbPiece(const CtMenuHost* h, uint8_t* fb, int id, int x, int y, int w, int col) {
  char nm[32]; long rec = 0x0C0B5EL + 11L * id;
  if (!id) return;
  CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm);
  if (!nm[0]) return;
  if (h->rom && h->romLen > rec) gameGlyph(h, fb, CtRomByte(h->rom, 0x400000L, rec), x, y);
  rbL1(x + 11, y, w, 8, col, CT_UI_A_LEFT, nm, 1);
}
static void rbScroll(uint8_t* fb, int x, int y, int hh, int rows, int n, int at) {
  static const uint8_t trilho[3] = { 0x12, 0x20, 0x34 }, dedo[3] = { 0x8F, 0xE6, 0xF5 };
  if (n <= rows) return;
  int th = hh * rows / n < 6 ? 6 : hh * rows / n, ty = y + (hh - th) * (at > n - rows ? n - rows : at) / (n - rows);
  fillA(fb, x, y, x + 2, y + hh, trilho, 255); fillA(fb, x, ty, x + 2, ty + th, dedo, 255);
}
// The round face of a member (a ring round it when `on`, dim otherwise): E800 | side << 4 | 8 when on | charId. 0 = no face.
static int rbRound(int charId, int x, int y, int side, int on) {
  if (!CtUiRosto(charId)) return 0;
  CtUiMIcon(x, y, 0xE800 | side << 4 | (on ? 8 : 0) | charId);
  return 1;
}
// Every member the menu lists, one over the other in `h` lines from y: the one pointed at on the beam of light.
static void rbRoster(const CtMenuHost* h, int y, int hh, int w, const CtMenuWideState* s) {
  const uint8_t* m = h->mem; int n = s->shop ? s->shop->nParty : 0;
  while (!s->shop && n < 9 && n < m[0x0085] && m[0x0D5F + n] != 0xFF) n++;
  if (n < 1) return;
  const int rh = hh / n > 17 ? 17 : hh / n, side = rh - 2 > 13 ? 13 : rh - 2;
  for (int r = 0; r < n; r++) {
    CtMenuPanel p; const int yy = y + 1 + r * rh, on = r == s->memScroll + s->memRow; char t[24];
    if (s->shop ? !rbPanelOf(h, s->shop->roster[r] & 7, &p) : !CtMenuPanelData(m, m[0x0D68 + r], &p)) continue;
    if (on) CtUiMPanel(0, yy, w, side, RB_BEAM);
    if (!rbRound(p.charId, 16 - side / 2, yy, side, on)) CtUiMIcon(12, yy + side / 2 - 4, on ? RB_ICON_ON : RB_ICON);
    rbL1(27, yy + side / 2 - 4, 72, 8, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, p.name ? p.name : "", 1);
    snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv);
    rbText(104, yy + side / 2 - 3, 32, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, t);
  }
}
// A gear piece: its type's icon centred on (cx, cy) and the name from x. An empty slot keeps the slot's icon and a dash.
static void rbWorn(const CtMenuHost* h, int id, int slot, int cx, int cy, int x, int w, int size, int col) {
  static const uint8_t vazio[4] = { 0x20, 0x2C, 0x2B, 0x2F };
  char nm[32] = ""; int code = id ? rbItemIcon(h, id) : vazio[slot & 3];
  if (id) CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm);
  CtUiMIcon(cx - 4, cy - 4, code);
  if (nm[0]) rbL1(x, cy - 4, w, size, col, CT_UI_A_LEFT, nm, 1); else rbText(x, cy - 4, w, size, CT_UI_C_DIM, CT_UI_A_LEFT, "\xE2\x80\x94");
}
// Under the name of the member whose page it is: a dot for each one of the list and, where they change it (`live`), the
// two buttons. The menu's are the pad's own paging pair ($299A back, $2999 on); the shop reads L and R as they are.
static char rbButton(uint8_t mask) { return mask & 0x20 ? 'L' : mask & 0x10 ? 'R' : mask & 0x80 ? 'A' : mask & 0x40 ? 'X' : 0; }
static int rbSwitch(const CtMenuHost* h, const CtMenuWideState* s, int live) {
  const uint8_t* m = h->mem; int n = s->shop ? s->shop->nParty : 0;
  while (!s->shop && n < 9 && n < m[0x0085] && m[0x0D5F + n] != 0xFF) n++;
  if (n < 2) return 0;
  const char k[2] = { s->shop ? 'L' : rbButton(m[0x299A]), s->shop ? 'R' : rbButton(m[0x2999]) };
  const int x = 49, end = x + (n - 1) * 6;
  for (int i = 0; i < 2 && live; i++) if (k[i]) {
    const char t[2] = { k[i], 0 }; const int kx = i ? end + 12 : 30;
    CtUiMPanel(kx, 14, 9, 7, RB_KEY); CtUiMTextLiteral(kx, 15, 1, 5, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
    rbText(i ? end + 4 : 39, 13, 8, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, i ? "\xC2\xBB" : "\xC2\xAB");
  }
  for (int i = 0; i < n; i++) CtUiMPanel(x + i * 6 - 1, 16, 3, 3, i == s->memScroll + s->memRow ? RB_DOT_ON : RB_DOT);
  return 1;
}
static void rebirthEquip(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), lw = nar ? 158 : 164, ch = s->selChar & 7;
  static const char* const key[4] = { "menu.rebirth.arma", "menu.rebirth.elmo", "menu.rebirth.armadura", "menu.rebirth.acessorio" };
  static const char* const nome[4] = { "Arma", "Elmo", "Armadura", "Acess\xC3\xB3rio" };
  const uint8_t* sh = h->mem + 0x2600 + (size_t)ch * 0x50;
  const int cand = s->sub == 2 && s->cand && s->cell >= 0 && s->cell < s->n ? s->cand[s->cell] : -1;
  const int list = s->sub == 2;                                // the pieces that fit, compared with the one worn
  CtMenuPanel p; int have = 0;
  for (int k = 0; k < 9 && !have; k++) have = CtMenuPanelData(h->mem, k, &p) && p.charId == ch;
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  CtUiMPanel(8, 2, 18, 18, RB_MEDAL);
  if (!s->sub) {
    CtUiMIcon(13, 7, RB_ICON_GEAR);
    rbL1(30, 5, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(0), 0);
    rbRoster(h, 25, 72, lw + 24, s);
  } else {                                                     // whose gear it is, and which slot
    if (!rbRound(ch, 9, 3, 16, 1)) CtUiMIcon(13, 7, RB_ICON_GEAR);
    const int sw = rbSwitch(h, s, s->sub == 1);
    if (have) rbL1(30, sw ? 1 : 5, 104, sw ? 11 : 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, p.name ? p.name : "", 1);
    CtUiMPanel(0, 24, 88, 11, CT_UI_P_BANNER);
    rbText(12, 26, 64, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, rbWord(key[s->slot & 3], nome[s->slot & 3]));
  }
  for (int i = 0; i < 4 && s->sub == 1; i++) {                 // what is worn, slot by slot
    const int y = 38 + i * 15, on = i == s->slot;
    if (on) CtUiMPanel(0, y, lw + 24, 12, RB_BEAM);
    CtUiMPanel(10, y, 12, 12, on ? RB_DISC : RB_DISC_OFF);
    rbWorn(h, sh[kGear[i]], i, 16, y + 6, 26, 120, 8, on ? CT_UI_C_NORMAL : CT_UI_C_DIM);
  }
  if (list) {                                                  // the pieces that fit the slot, four at a time
    const int top = 39, rh = 14, max = s->n > 4 ? s->n - 4 : 0, from = s->cell < 2 ? 0 : s->cell - 1 > max ? max : s->cell - 1;
    CtUiMPanel(8, top - 2, lw, 4 * rh + 3, CT_UI_P_MENU);
    for (int k = from; k < from + 4 && k < s->n; k++) {
      int y = top + (k - from) * rh, on = k == s->cell; char v[8];
      CtUiMPanel(11, y, lw - 14, rh - 1, on ? CT_UI_P_SELECT : CT_UI_P_COMMAND);
      if (on) CtUiMCursor(6, y + 2, CT_UI_K_ARROW);
      if (s->cand[k]) rbWorn(h, s->cand[k], s->slot, 21, y + 6, 29, 88, 8, CT_UI_C_NORMAL);
      snprintf(v, sizeof v, "%d", s->cnt[k]); rbText(lw - 31, y + 2, 24, 8, CT_UI_C_CYAN, CT_UI_A_RIGHT, v);
    }
    rbScroll(fb, lw + 1, top, 4 * rh - 1, 4, s->n, from);
  }
  // the member, large: beside the pieces worn, or under the name of the one pointed at
  const int mid = (lw + 30 + W) / 2 + 30, cx = mid > W - 46 ? W - 46 : mid;
  if (nar) {}                                                  // (no room in the narrow one)
  else if (rbPicture(ch)) CtUiMIcon(cx, 192, 168 << 8 | 0x80 | ch); else rbSprite(h, fb, ch, cx, 186, 3);
  // the numbers as they are and, on a piece of the list, as they would be: as many as the original page compares
  uint8_t now[11], neu[11], tmp[0x50];
  for (int i = 0; i < 11; i++) now[i] = neu[i] = sh[0x36 + i];
  if (cand >= 0) { memcpy(tmp, sh, sizeof tmp); tmp[kGear[s->slot]] = (uint8_t)cand; CtMenuRecalcDerived(tmp, neu); }
  const int ax = lw + (nar ? 24 : 42);                         // the arc of light the pieces hang from
  if (have) { p.hpMax = neu[9] | neu[10] << 8; if (p.hp > p.hpMax) p.hp = p.hpMax; }
  char desc[64]; const int worn = sh[kGear[s->slot & 3]], id = cand > 0 ? cand : s->sub ? worn : 0;
  const int has = id && CtMenuEquipDesc(id, desc, sizeof desc) > 0;
  if (!list) {
    static const uint8_t passo[4] = { 0, 7, 20, 36 };          // along the arc (rebirth/menu.gd, arco)
    CtUiMPanel(ax, 106, 36, 72, RB_ARC);
    if (have) rbCard(h, &p, ax + (nar ? 6 : 14), 108, 22, 1, 0);
    for (int i = 0; i < 4; i++) {
      const int x = ax + passo[i], y = 106 + i * 24;
      CtUiMPanel(x - 7, y - 7, 14, 14, RB_DISC_OFF);
      rbWorn(h, sh[kGear[i]], i, x, y, x + 12, nar ? W - x - 14 : 96, nar ? 7 : 8, CT_UI_C_NORMAL);
    }
  } else {                                                     // the piece pointed at, and the one it would replace
    const int x = lw + (nar ? 16 : 34), y = !has ? 28 : nar ? 53 : 43;
    CtUiMPanel(x + 10, 9, W - 16 - x, 14, RB_NAME);
    CtUiMPanel(x, 7, 18, 18, RB_MEDAL);
    rbWorn(h, id, s->slot, x + 9, 15, x + 22, nar ? 88 : 112, nar ? 8 : 10, CT_UI_C_NORMAL);
    if (has) rbDesc(x, W, desc, -1);
    if (cand > 0) {
      CtUiMPanel(x, y, nar ? W - 6 - x : 176, 12, RB_STRIP);
      rbText(x + 8, y + 3, 40, 6, CT_UI_C_CYAN, CT_UI_A_LEFT, rbWord("menu.rebirth.em_uso", "Em uso"));
      rbWorn(h, worn, s->slot, x + 42, y + 6, x + 50, nar ? 64 : 112, 7, CT_UI_C_DIM);
    }
    if (have) rbCard(h, &p, ax + (nar ? 6 : 14) - (nar ? 6 : 0), 108, nar ? 78 : 70, 1, 0);
  }
  CtUiMPanel(0, 99, 88, 11, CT_UI_P_BANNER);
  rbText(12, 101, 64, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, rbWord("menu.rebirth.atributos", "Atributos"));
  CtUiMPanel(8, 112, lw - 2, 83, CT_UI_P_MENU);
  static const uint8_t ordem[9] = { 7, 8, 0, 1, 2, 3, 4, 5, 6 };   // attack and defence first
  for (int r = 0; r < 9; r++) {
    const int i = ordem[r], y = 113 + r * 9, dif = cand >= 0 && neu[i] != now[i]; char v[8];
    if (r) CtUiMPanel(12, y, lw - 10, 1, RB_STRIP);
    CtUiMIcon(14, y, RB_ICON_STAT + i);
    if (i >= 7) rbText(26, y + 1, 64, 7, CT_UI_C_DIM, CT_UI_A_LEFT, i == 7 ? rbWord("menu.rebirth.ataque", "Ataque") : rbWord("menu.rebirth.defesa", "Defesa"));
    else rbL1(26, y + 1, 64, 7, CT_UI_C_DIM, CT_UI_A_LEFT, rbStat(i), 0);
    if (dif) {
      snprintf(v, sizeof v, "%d", now[i]); rbText(lw - 60, y + 1, 24, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, v);
      rbText(lw - 34, y + 1, 8, 7, CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
    }
    snprintf(v, sizeof v, "%d", neu[i]);
    rbText(lw - 24, y + 1, 24, 7, !dif ? CT_UI_C_NORMAL : neu[i] > now[i] ? CT_UI_C_CYAN : CT_UI_C_LOW, CT_UI_A_RIGHT, v);
  }
  rbFooter(h, W, s->sub ? NULL : rbHint(0));
  if (has && !list) rbVwf(12, 201, rbFootW(W) - 20, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, desc);
}
// The Equip page of the other interfaces, across the picture like the Items one: the members at the left, what is worn (or
// the pieces that fit the slot) in the middle, the numbers at the right and the piece's description below.
static void pieceRow(const CtMenuHost* h, uint8_t* fb, int id, int x, int y, const uint8_t* col, int maxX) {
  char nm[32]; long rec = 0x0C0B5EL + 11L * id;
  if (!id) return;
  CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm);
  if (h->rom && h->romLen > rec) gameGlyph(h, fb, CtRomByte(h->rom, 0x400000L, rec), x, y);
  txt(fb, nm, 1, x + 12, y, col, maxX);
}
static void renderEquip(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  static const char* const key[4] = { "menu.rebirth.arma", "menu.rebirth.elmo", "menu.rebirth.armadura", "menu.rebirth.acessorio" };
  static const char* const nome[4] = { "Arma", "Elmo", "Armadura", "Acess\xC3\xB3rio" };
  const uint8_t* m = h->mem; const uint8_t* sh = m + 0x2600 + (size_t)(s->selChar & 7) * 0x50;
  const int cand = s->sub == 2 && s->cand && s->cell >= 0 && s->cell < s->n ? s->cand[s->cell] : -1;
  headerOcto(h, fb, W, 0);
  int n = 0, who[3]; while (n < 9 && n < m[0x0085] && m[0x0D5F + n] != 0xFF) n++;
  for (int r = 0; r < 3; r++) who[r] = s->memScroll + r < n ? m[0x0D68 + s->memScroll + r] : -1;
  Box g = boxOf(&L.iGrupo, W), b = boxOf(&L.iLista, W);
  memberCards(h, fb, g, who, -1, s->memRow, s->sub == 0);
  if (n > 3) {                                                  // more members than cards: where the window is
    int hh = g.y1 - g.y0, th = hh * 3 / n, ty = g.y0 + (hh - th) * s->memScroll / (n - 3);
    fillA(fb, g.x1 + 2, ty, g.x1 + 4, ty + th, L.cor[C_BORDA], 255);
  }
  int xs = b.x1 - (b.x1 - b.x0) * 40 / 100;                     // the numbers' column
  Box e = { b.x0, b.y0, xs - 3, b.y1 }, q = { xs + 3, b.y0, b.x1, b.y1 };
  panel(fb, e, 0, 0); panel(fb, q, 0, 0);
  if (s->sub < 2) {                                             // what is worn, slot by slot
    int rh = (e.y1 - e.y0 - 10) / 4;
    for (int i = 0; i < 4; i++) {
      int y = e.y0 + 5 + i * rh, on = s->sub == 1 && i == s->slot;
      if (on) { if (gUi) CtUiMPanel(e.x0 + 4, y, e.x1 - e.x0 - 8, rh - 1, CT_UI_P_SELECT); else fillA(fb, e.x0 + 4, y, e.x1 - 4, y + rh - 1, L.cor[C_BORDA], 70);
                marker(fb, e.x0 + 8, y + rh / 2, L.cor[C_OURO]); }
      txt(fb, rbWord(key[i], nome[i]), 0, e.x0 + 18, y + 5, on ? L.cor[C_OURO] : L.cor[C_FRACO], e.x1 - 6);
      pieceRow(h, fb, sh[kGear[i]], e.x0 + 18, y + 18, L.cor[C_TEXTO], e.x1 - 6);
    }
  } else {                                                      // the pieces that fit the slot, under the worn one
    const int top = e.y0 + 40, rh = (e.y1 - 5 - top) / 8;
    txt(fb, rbWord(key[s->slot], nome[s->slot]), 0, e.x0 + 10, e.y0 + 6, L.cor[C_OURO], e.x1 - 50);
    txtR(fb, rbWord("menu.rebirth.em_uso", "Em uso"), 0, e.x1 - 12, e.y0 + 6, L.cor[C_FRACO]);
    pieceRow(h, fb, sh[kGear[s->slot]], e.x0 + 18, e.y0 + 18, L.cor[C_TEXTO], e.x1 - 6);
    divider(fb, e.x0 + 8, top - 7, e.x1 - e.x0 - 16);
    for (int r = 0; r < 8 && s->scroll + r < s->n; r++) {
      int k = s->scroll + r, y = top + r * rh, on = k == s->cell; char v[8];
      if (on) { if (gUi) CtUiMPanel(e.x0 + 4, y - 1, e.x1 - e.x0 - 14, rh, CT_UI_P_SELECT); else fillA(fb, e.x0 + 4, y - 1, e.x1 - 10, y + rh - 1, L.cor[C_BORDA], 70);
                marker(fb, e.x0 + 8, y + rh / 2 - 1, L.cor[C_OURO]); }
      pieceRow(h, fb, s->cand[k], e.x0 + 18, y + (rh - 8) / 2 - 1, L.cor[C_TEXTO], e.x1 - 30);
      snprintf(v, sizeof v, "%d", s->cnt[k]); txtR(fb, v, 0, e.x1 - 14, y + (rh - 8) / 2 - 1, L.cor[C_TEXTO]);
    }
    if (s->n > 8) {
      int hh = 8 * rh, th = hh * 8 / s->n < 6 ? 6 : hh * 8 / s->n, ty = top + (hh - th) * (s->scroll > s->n - 8 ? s->n - 8 : s->scroll) / (s->n - 8);
      fillA(fb, e.x1 - 7, top, e.x1 - 5, top + hh, L.cor[C_BARRA_FUNDO], 255); fillA(fb, e.x1 - 7, ty, e.x1 - 5, ty + th, L.cor[C_BORDA], 255);
    }
  }
  // the numbers as they are and, on a piece of the list, as they would be: as many as the original page compares
  uint8_t now[11], neu[11], tmp[0x50];
  for (int i = 0; i < 11; i++) now[i] = neu[i] = sh[0x36 + i];
  if (cand >= 0) { memcpy(tmp, sh, sizeof tmp); tmp[kGear[s->slot]] = (uint8_t)cand; CtMenuRecalcDerived(tmp, neu); }
  static const uint8_t ordem[9] = { 7, 8, 0, 1, 2, 3, 4, 5, 6 };   // attack and defence first
  int sr = (q.y1 - q.y0 - 10) / 9;
  for (int r = 0; r < 9; r++) {
    int i = ordem[r], y = q.y0 + 5 + r * sr + (sr - 8) / 2; char v[16];
    const char* nm = i == 7 ? rbWord("menu.rebirth.ataque", "Ataque") : i == 8 ? rbWord("menu.rebirth.defesa", "Defesa") : rbStat(i);
    if (cand >= 0 && neu[i] != now[i]) snprintf(v, sizeof v, "%d > %d", now[i], neu[i]); else snprintf(v, sizeof v, "%d", now[i]);
    txt(fb, nm, 0, q.x0 + 8, y, i >= 7 ? L.cor[C_TEXTO] : L.cor[C_FRACO], q.x1 - 10 - txtWidth(v, 0));
    if (gUi && cand >= 0 && neu[i] != now[i]) {                  // up or down, in the interface's own colours
      char a[8]; snprintf(a, sizeof a, "%d", neu[i]);
      CtUiMText(q.x1 - 32, y, 3, CT_UI_S_MENU, neu[i] > now[i] ? CT_UI_C_CYAN : CT_UI_C_LOW, CT_UI_A_RIGHT, a); CtUiMBreak();
      snprintf(a, sizeof a, "%d >", now[i]); txtR(fb, a, 0, q.x1 - 30, y, L.cor[C_FRACO]);
    } else txtR(fb, v, 0, q.x1 - 8, y, L.cor[C_TEXTO]);
  }
  Box d = boxOf(&L.iDesc, W); panel(fb, d, 0, 0);
  char desc[64]; int id = s->sub == 2 ? cand : s->sub == 1 ? sh[kGear[s->slot]] : -1;
  if (id > 0 && CtMenuEquipDesc(id, desc, sizeof desc) > 0) txtDesc(fb, desc, (int)strlen(desc), d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_TEXTO], d.x1 - 8);
  else if (!s->sub) txt(fb, L.dica[0], 0, d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_FRACO], d.x1 - 8);
}
static void rebirthTech(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), lw = nar ? 158 : 164, rx = lw + (nar ? 14 : 34), ch = s->selChar & 7, tab = (lw - 6) / 3;
  int ids[64], mp[64], grp[64], dim[64], n = CtMenuTechList(h, ch, s->tab, ids, mp, grp, dim, 64);
  const int cur = s->sub && s->cell >= 0 && s->cell < n ? s->cell : -1;
  static const char* const key[3] = { "menu.rebirth.simples", "menu.rebirth.duplas", "menu.rebirth.triplas" };
  static const char* const nome[3] = { "Simples", "Duplas", "Triplas" };
  char t[64]; CtMenuPanel me; int have = 0;
  for (int k = 0; k < 9 && !have; k++) have = CtMenuPanelData(h->mem, k, &me) && me.charId == ch;
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  CtUiMPanel(8, 2, 18, 18, RB_MEDAL);
  if (!s->sub) {                                               // whose techs: the whole party, as on the Equip page
    CtUiMIcon(13, 7, RB_ICON_TECH);
    rbL1(30, 5, 120, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(2), 0);
    rbRoster(h, 25, 72, lw + 24, s);
  } else {
    if (!rbRound(ch, 9, 3, 16, 1)) CtUiMIcon(13, 7, RB_ICON_TECH);
    const int sw = rbSwitch(h, s, s->sub == 1);
    if (have) rbL1(30, sw ? 1 : 5, 120, sw ? 11 : 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, me.name ? me.name : "", 1);
  }
  const int ty = s->sub ? 25 : 99, top = s->sub ? 41 : 113, rh = s->sub ? 18 : 10;
  for (int i = 0; i < 3; i++) {                                // Left / Right
    const int x = 9 + i * tab, on = i == s->tab;
    if (on) CtUiMPanel(x, ty, tab - 2, 11, RB_TAG);
    rbText(x + (tab - 2) / 2 - 20, ty + 2, 40, 7, on ? CT_UI_C_HIGHLIGHT : CT_UI_C_DIM, CT_UI_A_CENTER, rbWord(key[i], nome[i]));
  }
  CtUiMPanel(8, top - 2, lw - 2, 8 * rh + 3, CT_UI_P_MENU);
  for (int r = 0; r < 8 && s->scroll + r < n; r++) {
    int k = s->scroll + r, y = top + r * rh, on = k == cur; char nm[32]; long rec = 0x0C15C4L + 11L * ids[k];
    const int star = h->rom && h->romLen > rec && CtRomByte(h->rom, 0x400000L, rec) == 0x2F, col = dim[k] && !on ? CT_UI_C_DIM : CT_UI_C_NORMAL;
    CtMenuTechName(h->rom, h->romLen, ids[k], nm, sizeof nm);
    snprintf(t, sizeof t, "%d %s", mp[k], rbWord("menu.grupo.mp", L.pm));
    if (!s->sub) {                                             // a look at them, before going in
      if (r) CtUiMPanel(12, y, lw - 10, 1, RB_STRIP);
      if (star) CtUiMIcon(14, y + 1, 0x2F);
      rbL1(26, y + 1, 88, 7, col, CT_UI_A_LEFT, nm, 1);
      rbText(lw - 40, y + 1, 40, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
      continue;
    }
    // the one still to be learned lies on a dark strip
    CtUiMPanel(11, y, lw - 14, rh - 1, on ? CT_UI_P_SELECT : dim[k] ? RB_STRIP : RB_ROW);
    if (on && s->sub == 1) CtUiMCursor(6, y + 4, CT_UI_K_ARROW);
    if (star) CtUiMIcon(17, y + 4, 0x2F);
    rbL1(29, y + 4, 88, 8, col, CT_UI_A_LEFT, nm, 1);
    rbText(lw - 49, y + 4, 40, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  }
  if (s->sub) rbScroll(fb, lw + 1, top, 8 * rh - 1, 8, n, s->scroll);
  if (cur >= 0) {
    char nm[32], desc[64];
    CtMenuTechName(h->rom, h->romLen, ids[cur], nm, sizeof nm);
    CtUiMPanel(rx + 10, 9, W - 16 - rx, 14, RB_NAME);
    CtUiMPanel(rx, 7, 18, 18, RB_MEDAL); CtUiMIcon(rx + 5, 12, RB_ICON_TECH);
    rbL1(rx + 22, 11, nar ? 88 : 112, nar ? 8 : 10, CT_UI_C_NORMAL, CT_UI_A_LEFT, nm, 1);
    if (dim[cur] && s->tab == 0) {                             // the points it still needs, as the sheet says
      const uint8_t* sh = h->mem + 0x2600 + (size_t)ch * 0x50;
      snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.faltam", "Pontos que faltam:"), sh[0x2D] | sh[0x2E] << 8);
      rbText(rx + 6, nar ? 51 : 43, nar ? 112 : 160, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, t);
    }
    if (CtMenuTechDesc(ids[cur], desc, sizeof desc) > 0) {
      rbDesc(rx, W, desc, -1);
    }
  }
  if (!s->sub) {                                               // the member, as on the Equip page
    const int mid = (lw + 30 + W) / 2 + 30, cx = mid > W - 46 ? W - 46 : mid;
    if (nar) {} else if (rbPicture(ch)) CtUiMIcon(cx, 192, 168 << 8 | 0x80 | ch); else rbSprite(h, fb, ch, cx, 186, 3);
    if (have) rbCard(h, &me, lw + (nar ? 30 : 56), 108, 22, 1, 0);
  }
  else if (s->sub == 2) {                                      // who receives it
    CtMenuWideState st = *s; st.all = cur >= 0 && CtMenuTechAllParty(ids[cur]);
    rbParty(h, fb, rx - 4, W - 6, nar ? 57 : 142, 2, s->slot, &st);
  }
  else {
    const int py = cur >= 0 && dim[cur] && s->tab == 0 ? 64 : 57;   // who performs it: the caster first, then the partners
    CtMenuPanel p[3], q; int c = 0, mask = cur >= 0 && h->rom && h->romLen > 0x0C2963L + grp[cur] ? CtRomByte(h->rom, 0x400000L, 0x0C2963L + grp[cur]) : 0;
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < 9 && c < 3; k++)
      if (CtMenuPanelData(h->mem, k, &q) && (pass ? q.charId != ch && (mask & 0x80 >> q.charId) : q.charId == ch)) p[c++] = q;
    rbGroup(h, fb, rx - 4, W - 6, nar ? py : 142, 2, p, c);
    for (int i = 0; i < c && cur >= 0; i++) {
      int cw = (W - 6 - rx + 4) / 3, cx = rx - 4 + (W - 2 - rx) * (2 * i + 1) / (2 * c);
      snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.custo", "Custo"),
               CtMenuTechMp(p[i].charId, ids[cur], s->tab, h->mem[0x2600 + (size_t)p[i].charId * 0x50 + 0x2A]));
      if (nar) { rbText(W - 46, py + 2 + i * RB_PILHA, 40, 6, CT_UI_C_CYAN, CT_UI_A_RIGHT, t); continue; }
      CtUiMPanel(cx - cw / 2 + 2, 185, cw - 4, 10, RB_STRIP);
      rbText(cx - 24, 187, 48, 6, CT_UI_C_CYAN, CT_UI_A_CENTER, t);
    }
  }
  rbFooter(h, W, s->sub ? NULL : rbHint(2));
}

// ---- The party (Form / the exchange), Save and the load list ----
// One member of the party's list: the name and the level, HP and MP, and, on a tall row, attack and defence.
static void rbMemberRow(const CtMenuHost* h, int slot, int x, int y, int w, int hh, const CtMenuWideState* s) {
  CtMenuPanel p; char t[64];
  if (!CtMenuPanelData(h->mem, slot, &p)) return;
  const int on = slot == s->cell, up = slot == s->picked;
  const int lock = slot < 3 && h->glb && (h->glb[0x01DF] & (0x80 >> p.charId));   // the story keeps this one in the party
  const int col = lock ? CT_UI_C_DIM : up && !on ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, soft = on || up ? col : CT_UI_C_DIM;
  const int tall = hh > 40, y1 = y + (tall ? 6 : 3);
  CtUiMPanel(x, y, w, hh - 1, on ? CT_UI_P_SELECT : lock || up ? RB_STRIP : CT_UI_P_COMMAND);
  const int face = rbFace(p.charId, x + w, y, hh - 1, 0), slim = tall && face && w < 160;
  const int free_ = w - (tall && !slim ? face * 2 / 3 : face), sz = tall && !slim ? 7 : 6;   // (a wide row's text may enter the face's faded side)
  if (on || (up && s->pickBlink)) CtUiMCursor(x + 1, y1, CT_UI_K_ARROW);
  rbL1(x + 11, y1, free_ - (face ? 34 : 50), tall ? 10 : 8, col, CT_UI_A_LEFT, p.name ? p.name : "", 1);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), p.lv);
  rbText(x + free_ - (!face ? 36 : slim ? 33 : tall ? 38 : 32), y1 + (tall ? 1 : 0), 32, 7, soft, CT_UI_A_RIGHT, t);
  const char* const pv = rbWord("menu.grupo.hp", L.pv), * const pm = rbWord("menu.grupo.mp", L.pm);
  const int y2 = y + (tall ? 21 : face && hh >= 32 ? 14 : 13), half = slim ? 40 : (free_ - 14) / 2, three = face && !tall && hh >= 32;   // three: HP and MP one over the other
  snprintf(t, sizeof t, "%s %d/%d", pv, p.hp, p.hpMax); rbText(x + 11, y2, three ? free_ - 3 : half, sz, soft, CT_UI_A_LEFT, t);
  snprintf(t, sizeof t, "%s %d/%d", pm, p.mp, p.mpMax); rbText(three ? x + 11 : x + 11 + half, three ? y2 + 8 : y2, three ? free_ - 3 : half, sz, soft, CT_UI_A_LEFT, t);
  if (three) rbElement(p.charId, x + free_ - (w < 100 ? 9 : 14), y2 + (w < 100 ? 6 : 2)); else rbElement(p.charId, x + free_ - (slim ? 38 : tall && face ? 44 : 40), y1 - 1);
  if (!tall) return;
  const uint8_t* sh = h->mem + 0x2600 + (size_t)p.charId * 0x50;
  snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.ataque", "Ataque"), sh[0x3D]); rbText(x + 11, y + 33, half, sz, soft, CT_UI_A_LEFT, t);
  snprintf(t, sizeof t, "%s %d", tall && w < 170 && rbEnglish() ? "Def." : rbWord("menu.rebirth.defesa", "Defesa"), sh[0x3E]); rbText(x + 11 + half, y + 33, half, sz, soft, CT_UI_A_LEFT, t);
}
static void rebirthForm(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const char* hint = s->picked >= 0 ? rbWord("menu.rebirth.trocar_com", "Escolha com quem trocar")
                                    : rbWord("menu.rebirth.trocar", "Escolha quem vai trocar de lugar");
  CtMenuPanel q;
  if (!s->sub) {                                               // the X menu: the three in the party change places
    const int lw = rbNarrow(W) ? 156 : 182;
    CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
    rbTitle(RB_ICON_PARTY); rbL1(30, 5, 120, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(4), 0);
    CtUiMPanel(8, 29, lw - 2, 3 * 54 + 5, CT_UI_P_MENU);
    for (int i = 0; i < 3; i++) rbMemberRow(h, i, 11, 32 + i * 54, lw - 14, 54, s);
    if (!rbNarrow(W)) rbParty(h, fb, lw + 14, W - 6, 134, 3, s->cell, s);
    else if (s->cell >= 0 && CtMenuPanelData(h->mem, s->cell, &q)) {   // the narrow one: only the member pointed at
      const int cx = (lw + 10 + W) / 2;
      if (rbPicture(q.charId)) CtUiMIcon(cx, 134, 126 << 8 | 0x80 | q.charId); else rbSprite(h, fb, q.charId, cx, 130, 3);
      rbCard(h, &q, lw + 14, W - 22 - lw, 139, 1, 1);
    }
    rbFooter(h, W, hint); return;
  }
  const int nar = rbNarrow(W), cw = nar ? 98 : 112, top = 41, rx = 2 * cw + (nar ? 16 : 26);     // the exchange: the party, the reserve, the one pointed at
  int res = 0; for (int i = 3; i < 9; i++) res += !(h->mem[0x2980 + i] & 0x80);
  const int rh = (CtUiRosto(0) || CtUiRosto(1)) && res <= 4 ? 32 : 25;   // taller with the faces
  CtUiMPanel(0, 0, rx + 20, WH, CT_UI_P_DIALOGUE);
  rbTitle(RB_ICON_PARTY); rbL1(30, 5, 120, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(4), 0);
  for (int c = 0; c < 2; c++) {
    const int x = 8 + c * (cw + 6), n = c ? 6 : 3; int row = 0, have = 0;
    for (int i = 0; i < n; i++) have += !(h->mem[0x2980 + c * 3 + i] & 0x80);
    rbText(x + 4, 28, cw - 8, 7, CT_UI_C_CYAN, CT_UI_A_LEFT, c ? rbWord("menu.rebirth.reserva", "Reserva") : rbWord("menu.rebirth.no_grupo", "No grupo"));
    if (have) CtUiMPanel(x, top - 3, cw, have * rh + 5, CT_UI_P_MENU);
    for (int i = 0; i < n; i++) {
      const int slot = c * 3 + i;
      if (h->mem[0x2980 + slot] & 0x80) continue;
      rbMemberRow(h, slot, x + 3, top + row++ * rh, cw - 6, rh, s);
    }
  }
  CtMenuPanel p;
  if (s->cell >= 0 && CtMenuPanelData(h->mem, s->cell, &p)) {
    const int w = W - 8 - rx, cx = rx + w / 2;
    if (rbPicture(p.charId)) CtUiMIcon(cx, 146, 138 << 8 | 0x80 | p.charId); else rbSprite(h, fb, p.charId, cx, 140, 3);
    rbCard(h, &p, rx + 2, w > 120 ? 120 : nar && w > 75 ? 75 : w, 150, 0, 1);
  }
  rbFooter(h, W, hint);
}
// The saved games: the slots on the left; on the right what the one pointed at holds. `s->cell` 3 = New Game (load only).
static void rebirthSaves(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const int nar = rbNarrow(W), load = s->screen == 7, lw = nar ? 158 : 182, rx = lw + (nar ? 10 : 18), page = CtMenuSavePageShown(), top = load ? 50 : 32, rh = load ? 48 : 54;
  char t[96], u[96];
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  rbTitle(RB_ICON_SAVE);
  if (load) rbText(30, 5, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.carregar", "Carregar"));
  else rbL1(30, 5, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(5), 0);
  if (page >= 0) {                                             // Left / Right turn the pages of slots
    snprintf(t, sizeof t, "\xC2\xAB  %d-%d  \xC2\xBB", page * 3 + 1, page * 3 + 3);
    rbText(lw - 60, 11, 56, 8, CT_UI_C_DIM, CT_UI_A_RIGHT, t);
  }
  if (load) {
    const int on = s->cell == 3;
    CtUiMPanel(11, 28, lw - 14, 15, on ? CT_UI_P_SELECT : CT_UI_P_COMMAND);
    if (on) CtUiMCursor(12, 32, CT_UI_K_ARROW);
    gameLabel(h, 0x15, 0, "New Game", t, sizeof t); rbL1(24, 31, 120, 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1);
  }
  CtUiMPanel(8, top - 3, lw - 2, 3 * rh + 5, CT_UI_P_MENU);
  for (int i = 0; i < CT_MENU_SAVE_SLOTS; i++) {
    CtMenuSaveSummary v; const int y = top + i * rh, on = i == s->cell;
    const int used = CtMenuSaveSlot(h, i, &v) && CtMenuSaveSlotValid(h->sram, h->sramLen, i);
    const int soft = on ? CT_UI_C_NORMAL : CT_UI_C_DIM;
    CtUiMPanel(11, y, lw - 14, rh - 1, on ? CT_UI_P_SELECT : used ? CT_UI_P_COMMAND : RB_STRIP);
    if (on && !s->prompt) CtUiMCursor(12, y + rh / 2 - 4, CT_UI_K_ARROW);
    snprintf(t, sizeof t, "%d", i + 1 + (page < 0 ? 0 : page * 3));
    rbText(20, y + rh / 2 - 9, 24, 16, used || on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, t);
    const char* c = CtMenuLoaderChapter(used ? h->sram[CtMenuSaveSlotBase(i) + 0x0603] : 0, used);
    rbVwf(48, y + (used ? 7 : rh / 2 - 5), nar ? 96 : 112, 9, used || on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, c);
    if (!used) continue;
    const uint8_t* sh = h->sram + CtMenuSaveSlotBase(i) + 0x0200 + (size_t)(v.leaderId & 7) * 0x50;
    snprintf(u, sizeof u, "%s", v.leaderId & 0x80 ? "" : CtGetName(v.leaderId & 7));
    rbL1(48, y + 21, 56, 7, soft, CT_UI_A_LEFT, u, 1);
    if (!(v.leaderId & 0x80)) { snprintf(t, sizeof t, "%s %d", rbWord("menu.grupo.nivel", L.nv), sh[0x12]); rbText(108, y + 21, 40, 7, soft, CT_UI_A_LEFT, t); }
    const char* d = CtMenuSaveDateShown(i);
    rbText(48, y + 33, nar ? 96 : 112, 6, soft, CT_UI_A_LEFT, *d ? d : "--/--/---- --:--");
  }
  const char* hint = load ? rbWord("menu.rebirth.dica_carregar", "Escolha o jogo para continuar")
                          : rbWord("menu.rebirth.dica_salvar", "Escolha onde salvar");
  if (load) { CtUiMPanel(0, 198, rbFootW(W), 23, CT_UI_P_MESSAGE); rbText(12, 205, rbFootW(W) - 20, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, hint); }
  else rbFooter(h, W, s->prompt ? NULL : hint);
  if (s->cell < 0 || s->cell >= CT_MENU_SAVE_SLOTS) return;
  CtMenuHost hp = *h; CtMenuSaveSummary v;                     // (right after a save the original's panel is a frame behind)
  if (h->sramPanel) hp.sram = h->sramPanel;
  const int used = CtMenuSaveSlot(&hp, s->cell, &v) && CtMenuSaveSlotValid(hp.sram, hp.sramLen, s->cell);
  if (used) {
    const char* era = CtMenuLoaderEra(v.locId);
    CtUiMPanel(rx, 10, 120, 13, CT_UI_P_BANNER); rbVwf(rx + 12, 12, 96, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, era);
    CtUiMPanel(rx, 26, W - 6 - rx, nar ? 23 : 13, CT_UI_P_MESSAGE);
    char g[24]; gameLabel(h, 0x02, 1, "G", g, sizeof g);
    snprintf(t, sizeof t, "%s  %02d:%02d", rbWord("menu.rebirth.tempo", "Tempo"), v.hh, v.mm); rbText(rx + 8, 29, 56, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
    snprintf(t, sizeof t, "%d %s", v.gold, g); rbL1(rx + 68, 29, 56, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, t, 1);
    snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.salvo", "Vezes salvo:"), v.saveNo); rbText(rx + (nar ? 8 : 124), nar ? 39 : 29, 64, 7, CT_UI_C_DIM, CT_UI_A_LEFT, t);
  }
  if (s->prompt) {                                             // the overwrite question, in the party's place
    const int x = rx + 6, w = W - 18 - rx;
    CtUiMPanel(x, 70, w, 74, CT_UI_P_MENU);
    rbText(x + 6, 80, w - 12, nar ? 7 : 9, CT_UI_C_NORMAL, CT_UI_A_CENTER, rbWord("menu.rebirth.apagar", "Substituir o jogo salvo?"));
    for (int k = 0; k < 2; k++) {
      const int y = 100 + k * 19, on = s->prompt == 3 + k;
      CtUiMPanel(x + 20, y, w - 40, 15, on ? CT_UI_P_SELECT : CT_UI_P_COMMAND);
      if (on) CtUiMCursor(x + 22, y + 3, CT_UI_K_ARROW);
      gameLabel(h, 0x25, 3 + k, k ? "No" : "Yes", t, sizeof t); rbL1(x + 36, y + 3, w - 72, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, t, 1);
    }
    return;
  }
  if (!used) return;
  CtMenuPanel p[3]; int n = 0; const uint8_t* sr = hp.sram + CtMenuSaveSlotBase(s->cell);
  for (int j = 0; j < 3; j++) {
    const int id = sr[0x0580 + j]; if (id & 0x80 || (id & 7) > 6) continue;
    const uint8_t* sh = sr + 0x0200 + (size_t)(id & 7) * 0x50; CtMenuPanel* q = &p[n++];
    q->charId = id & 7; q->lv = sh[0x12]; q->name = CtGetName(id & 7);
    q->hp = sh[3] | sh[4] << 8; q->mp = sh[7] | sh[8] << 8; q->mpMax = sh[9] | sh[10] << 8;
    q->hpMax = sh[0x3F] | sh[0x40] << 8; if (q->hpMax < q->hp) q->hpMax = sh[5] | sh[6] << 8;
  }
  rbSheets = sr + 0x0200; rbGroup(h, fb, rx - 4, W - 6, nar ? 54 : 146, 2, p, n); rbSheets = NULL;
}

// ---- The shop ----
// Attack or defence of one member with the piece pointed at: the number, and the one it replaces when they differ.
static void rbChange(int x, int y, int was, int now) {
  char v[8]; snprintf(v, sizeof v, "%d", now);
  rbText(x + 28, y, 18, 8, now > was ? CT_UI_C_CYAN : now < was ? CT_UI_C_LOW : CT_UI_C_NORMAL, CT_UI_A_RIGHT, v);
  if (now == was) return;
  snprintf(v, sizeof v, "%d", was);
  rbText(x, y + 1, 18, 7, CT_UI_C_DIM, CT_UI_A_RIGHT, v); rbText(x + 19, y + 1, 9, 7, CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
}
static void rebirthShop(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuShop* const p = s->shop; char t[96], g[24], nm[32], desc[64];
  if (p->sub >= 6) {                                           // the equip sub-mode is the Equip page over the shop's lists
    CtMenuWideState e = *s; const int k = p->sub == 6 ? p->cell - 0x0C : p->member;
    if (k < 0 || k >= p->nRoster) return;
    e.sub = p->sub - 6; e.selChar = p->roster[k] & 7; e.slot = p->slot & 3;
    e.memScroll = p->nParty > 3 ? (k < 1 ? 0 : k > p->nParty - 2 ? p->nParty - 3 : k - 1) : 0; e.memRow = k - e.memScroll;
    e.cand = p->eqCand; e.cnt = p->eqCnt; e.n = p->eqCount; e.scroll = p->eqScroll; e.cell = p->eqScroll + p->cell - 4;
    rebirthEquip(h, fb, W, &e); return;
  }
  const int nar = rbNarrow(W), lw = nar ? 160 : 182, rx = lw + (nar ? 10 : 18), rw = W - 6 - rx, top = 54, rh = 17, tab = lw / 2;
  const int sell = p->sub == 3 || p->sub == 4 || (p->sub == 1 && p->cell == 9), open = p->sub != 1, many = p->sub >= 4;
  const uint32_t gold = h->mem[0x2C53] | h->mem[0x2C54] << 8 | (uint32_t)h->mem[0x2C55] << 16;
  gameLabel(h, 0x02, 1, "G", g, sizeof g);
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  rbText(12, 7, 120, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.loja", "Loja"));
  for (int i = 0; i < 3; i++) {                                // Left / Right: buy, sell; Down: the party's gear
    const int x = i == 1 ? 9 + tab : 9, y = i == 2 ? 37 : 23, w = i == 2 ? lw - 4 : tab - 4, on = i == sell;
    static const char* const key[3] = { "menu.rebirth.comprar", "menu.rebirth.vender", "menu.rebirth.equipar_grupo" };
    static const char* const nome[3] = { "Comprar", "Vender", "Equipar o grupo" };
    CtUiMPanel(x, y, w, 12, on ? RB_TAB_ON : CT_UI_P_BANNER);   // selecionada: a mesma etiqueta hexagonal, em azul (sem o retângulo)
    if (on && !open) CtUiMCursor(x + 3, y + 2, CT_UI_K_ARROW);
    rbText(x + 14, y + 2, w - 28, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, rbWord(key[i], nome[i]));
  }
  uint8_t ids[257], cnt[257]; int n = 0;                       // the list, also shown (unlit) before it is opened
  if (!sell) for (; n < p->nList && n < 32; n++) ids[n] = p->list[n];
  else if (open) for (; n < p->nSell && n < 256; n++) { ids[n] = p->sellId[n]; cnt[n] = p->sellCnt[n]; }
  else for (int x = 0; x < 256; x++) if (CtMenuShopSellable(h->rom, h->romLen, h->mem[0x2400 + x])) { ids[n] = h->mem[0x2400 + x]; cnt[n++] = h->mem[0x2500 + x]; }
  const int at = !open ? 0 : sell ? p->sellScroll : p->buyScroll, row = !open ? -1 : many ? (sell ? p->sellRow : p->buyRow) : p->cell;
  CtUiMPanel(8, top - 3, lw - 2, 8 * rh + 5, CT_UI_P_MENU);
  for (int r = 0; r < 8 && at + r < n; r++) {
    const int id = ids[at + r], y = top + r * rh, on = r == row;
    const int price = sell ? CtMenuShopSellPrice(h->rom, h->romLen, id) : p->price[id], poor = !sell && (uint32_t)price > gold;
    CtUiMPanel(11, y, lw - 14, rh - 1, on ? CT_UI_P_SELECT : poor ? RB_STRIP : CT_UI_P_COMMAND);
    if (on && !many) CtUiMCursor(12, y + 4, CT_UI_K_ARROW);
    rbPiece(h, fb, id, 22, y + 4, 80, poor ? CT_UI_C_DIM : CT_UI_C_NORMAL);
    if (sell) { snprintf(t, sizeof t, "x%d", cnt[at + r]); rbText(lw - 72, y + 5, 16, 7, on ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_RIGHT, t); }
    snprintf(t, sizeof t, "%d %s", price, g); rbL1(lw - 52, y + 4, 45, 8, poor ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t, 1);
  }
  if (!n) rbText(22, top + 4, 144, 8, CT_UI_C_DIM, CT_UI_A_LEFT, rbWord("menu.rebirth.nada_vender", "Nada para vender"));
  rbScroll(fb, lw + 1, top, 8 * rh - 1, 8, n, at);
  rbFooter(h, W, many ? rbWord("menu.rebirth.dica_quantidade", "Esquerda e direita: 1   Cima e baixo: 10")
               : !open ? rbWord("menu.rebirth.dica_loja", "Baixo: equipar o grupo")
               : sell ? rbWord("menu.rebirth.dica_vender", "Escolha o que vender") : rbWord("menu.rebirth.dica_comprar", "Escolha o que comprar"));
  const int id = open && row >= 0 && at + row < n ? ids[at + row] : 0, known = id && id == p->curId;
  if (!id) { rbParty(h, fb, rx - 4, W - 6, nar ? 54 : 142, 2, -1, s); return; }
  // the piece pointed at: its name, what it does, how many there are
  CtMenuItemName(h->rom, h->romLen, id, nm, sizeof nm);
  CtUiMPanel(rx, 10, 104, 13, CT_UI_P_BANNER); rbL1(rx + 12, 12, 88, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nm, 1);
  if (CtMenuItemDescText(id, desc, sizeof desc) && desc[strspn(desc, " ")]) rbDesc(rx, W, desc, -1);
  int have = 0; for (int x = 0; x < 256; x++) if (h->mem[0x2400 + x] == id) { have = h->mem[0x2500 + x]; break; }
  const int wear = CtMenuShopEquipMask(h->rom, h->romLen, id);
  snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.na_bolsa", "Na bolsa:"), have); rbText(rx + (nar ? 4 : 8), nar ? 51 : 43, nar ? 56 : 72, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, t);
  if (wear && known) { snprintf(t, sizeof t, "%s %d", rbWord("menu.rebirth.equipados", "Equipados:"), p->equipped); rbText(rx + (nar ? 64 : 84), nar ? 51 : 43, nar ? 56 : 80, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, t); }
  if (many) {                                                  // how many, and what it comes to
    const int x = rx + 6, w = rw - 12; const uint32_t end = sell ? gold + p->total : gold - p->total;
    CtUiMPanel(x, 62, w, 110, CT_UI_P_MENU);
    rbText(x + 8, 69, w - 16, 9, CT_UI_C_NORMAL, CT_UI_A_CENTER, sell ? rbWord("menu.rebirth.vender_quantos", "Vender quantos?") : rbWord("menu.rebirth.comprar_quantos", "Comprar quantos?"));
    CtUiMPanel(x + 20, 84, w - 40, 24, CT_UI_P_SELECT);
    rbText(x + 24, 91, 16, 9, p->qty > 1 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xAB");
    rbText(x + w - 40, 91, 16, 9, p->qty + 1 < p->curMax1 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB");
    snprintf(t, sizeof t, "%d", p->qty); rbText(x + 44, 87, w - 88, 16, CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
    for (int i = 0; i < 3; i++) {
      const int y = 113 + i * 19;
      static const char* const key[3] = { "menu.rebirth.preco", "menu.rebirth.total", "menu.rebirth.fica_com" };
      static const char* const nome[3] = { "Pre\xC3\xA7o", "Total", "Voc\xC3\xAA fica com" };
      CtUiMPanel(x + 6, y, w - 12, 16, RB_STRIP);
      rbText(x + (nar ? 9 : 14), y + 4, nar ? 48 : 80, nar ? 7 : 8, i == 1 ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(key[i], nome[i]));
      snprintf(t, sizeof t, "%u %s", (unsigned)(i == 0 ? (uint32_t)p->unit : i == 1 ? p->total : end > 9999999u ? 9999999u : end), g);
      rbL1(x + w - (nar ? 57 : 82), y + 4, nar ? 48 : 68, nar ? 7 : 8, i == 1 ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_RIGHT, t, 1);
    }
    return;
  }
  if (!wear) { rbParty(h, fb, rx - 4, W - 6, nar ? 57 : 142, 2, -1, s); return; }
  const int xa = nar ? rx + 28 : rx + 82, xd = nar ? rx + 74 : rx + 138, ty = nar ? 70 : 68;                       // gear: what it would change on each member
  rbText(xa, ty - 10, 48, 6, CT_UI_C_CYAN, CT_UI_A_RIGHT, rbWord("menu.rebirth.ataque", "Ataque"));
  rbText(xd, ty - 10, 48, 6, CT_UI_C_CYAN, CT_UI_A_RIGHT, rbWord("menu.rebirth.defesa", "Defesa"));
  for (int k = 0; k < p->nRoster && k < 7; k++) {
    const int c = p->roster[k] & 7, y = ty + k * 18, use = known && p->eqBy[k], can = (wear & (0x80 >> c)) != 0;
    CtUiMPanel(rx, y, rw, 16, RB_STRIP);
    rbL1(rx + (nar ? 4 : 8), y + 4, nar ? 32 : 46, nar ? 7 : 8, use && nar ? CT_UI_C_CYAN : can ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, CtGetName(c), 1);
    if (use && !nar) rbText(rx + 54, y + 5, 32, 6, CT_UI_C_CYAN, CT_UI_A_LEFT, rbWord("menu.rebirth.em_uso", "Em uso"));
    if (!can) { rbText(xa + 28, y + 4, 18, 8, CT_UI_C_DIM, CT_UI_A_RIGHT, "-"); rbText(xd + 28, y + 4, 18, 8, CT_UI_C_DIM, CT_UI_A_RIGHT, "-"); continue; }
    rbChange(xa, y + 4, p->atkOld[k], known ? p->atkNew[k] : p->atkOld[k]);
    rbChange(xd, y + 4, p->defOld[k], known ? p->defNew[k] : p->defOld[k]);
  }
}

// ---- The settings ----
static const struct { const char *key, *nome, *kd, *dica; } rbAjuste[CT_MENU_CONFIG_ROWS] = {
  { "menu.rebirth.aj.som", "Som", "menu.rebirth.aj.som.d", "Est\xC3\xA9reo para fones ou duas caixas; mono para uma s\xC3\xB3." },
  { "menu.rebirth.aj.modo", "Modo de batalha", "menu.rebirth.aj.modo.d", "Ativo: a luta n\xC3\xA3o para. Espera: o tempo para enquanto voc\xC3\xAA escolhe nas listas." },
  { "menu.rebirth.aj.menu", "Lembrar op\xC3\xA7\xC3\xA3o do menu", "menu.rebirth.aj.menu.d", "O menu guarda o lugar em que voc\xC3\xAA parou." },
  { "menu.rebirth.aj.comando", "Lembrar comando da luta", "menu.rebirth.aj.comando.d", "Na luta, cada um come\xC3\xA7" "a no \xC3\xBAltimo comando que usou." },
  { "menu.rebirth.aj.tecnica", "Lembrar t\xC3\xA9" "cnica e item", "menu.rebirth.aj.tecnica.d", "Na luta, as listas abrem na \xC3\xBAltima escolha." },
  { "menu.rebirth.aj.descricao", "Descri\xC3\xA7\xC3\xA3o na luta", "menu.rebirth.aj.descricao.d", "Mostra o que faz cada t\xC3\xA9" "cnica e item durante a luta." },
  { "menu.rebirth.aj.luta", "Velocidade da luta", "menu.rebirth.aj.luta.d", "1 \xC3\xA9 a mais r\xC3\xA1pida, 8 a mais lenta." },
  { "menu.rebirth.aj.mensagem", "Velocidade das mensagens", "menu.rebirth.aj.mensagem.d", "Mensagens da luta: 1 \xC3\xA9 a mais r\xC3\xA1pida, 8 a mais lenta." },
  { "menu.rebirth.aj.cor", "Cor das janelas", "menu.rebirth.aj.cor.d", "Cor das janelas do visual original. As telas do Rebirth n\xC3\xA3o mudam." },
  { "menu.rebirth.aj.barra", "Barra de tempo", "menu.rebirth.aj.barra.d", "Estilo da barra de tempo na luta, ou nenhuma." },
  { "menu.rebirth.aj.controle", "Controles", "menu.rebirth.aj.controle.d", "Os bot\xC3\xB5" "es do jogo ou os que voc\xC3\xAA escolher." } };
static const char* rbAjusteValor(int cell, const uint8_t* c, char* t, int cap) {   // what a setting is now
  const char* const sim = rbWord("menu.rebirth.sim", "Sim"), * const nao = rbWord("menu.rebirth.nao", "N\xC3\xA3o");
  const char* v = "";
  switch (cell) {
    case 0: v = c[0] ? rbWord("menu.rebirth.mono", "Mono") : rbWord("menu.rebirth.estereo", "Est\xC3\xA9reo"); break;
    case 1: v = c[3] ? rbWord("menu.rebirth.ativo", "Ativo") : rbWord("menu.rebirth.espera", "Espera"); break;
    case 2: v = c[2] ? sim : nao; break;
    case 3: v = c[7] ? sim : nao; break;
    case 4: v = c[8] ? sim : nao; break;
    case 9: v = c[9] ? sim : nao; break;
    case 7: if (c[4] & 3) snprintf(t, (size_t)cap, "%s %d", rbWord("menu.rebirth.estilo", "Estilo"), c[4] & 3); v = c[4] & 3 ? t : rbWord("menu.rebirth.nenhuma", "Nenhuma"); break;
    case 8: v = c[1] ? rbWord("menu.rebirth.pessoal", "Personalizados") : rbWord("menu.rebirth.padrao", "Padr\xC3\xA3o"); break;
  }
  return v;
}
static void rebirthConfig(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const uint8_t* const c = h->mem + 0x0D86;                    // the working settings
  const int nar = rbNarrow(W), lw = nar ? 180 : 212, rx = lw + (nar ? 10 : 18), rw = W - (nar ? 4 : 6) - rx, top = 29, rh = 15, edit = s->sub == 2; int cur = CT_MENU_CONFIG_ROWS - 1;
  char t[24];
  if (!edit) for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) if (CtMenuConfigRowCell[i] == (s->cell == 5 ? 10 : s->cell)) cur = i;
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  rbTitle(RB_ICON_SETUP); rbL1(30, 5, 120, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbOption(3), 0);
  CtUiMPanel(8, top - 3, lw - 2, CT_MENU_CONFIG_ROWS * rh + 5, CT_UI_P_MENU);
  for (int i = 0; i < CT_MENU_CONFIG_ROWS; i++) {
    const int y = top + i * rh, on = i == cur, cell = CtMenuConfigRowCell[i], vx = nar ? 112 : 124, vw = lw - 6 - vx, steps = cell == 10 ? c[5] : cell == 11 ? c[10] : cell == 6 ? c[6] : -1;
    CtUiMPanel(11, y, lw - 8, rh - 1, on ? CT_UI_P_SELECT : CT_UI_P_COMMAND);
    if (on && !edit) CtUiMCursor(12, y + 3, CT_UI_K_ARROW);
    rbText(22, y + 3, vx - 24, nar ? 7 : 8, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord(rbAjuste[i].key, rbAjuste[i].nome));
    if (on && !edit) { rbText(vx, y + 3, 8, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, "\xC2\xAB"); rbText(vx + vw - 8, y + 3, 8, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, "\xC2\xBB"); }
    if (steps >= 0) for (int k = 0; k < 8; k++) {              // 1..8, the one in use lit
      const int x = vx + 9 + k * (vw - 18) / 8; snprintf(t, sizeof t, "%d", k + 1);
      rbText(x, y + (k == steps ? 2 : 4), 8, k == steps ? 10 : 6, k == steps ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_CENTER, t);
    } else {
      const char* v = rbAjusteValor(cell, c, t, sizeof t);
      rbText(vx + 8, y + 3, vw - 16, 8, CT_UI_C_NORMAL, CT_UI_A_CENTER, v);
    }
  }
  CtUiMPanel(rx, 10, nar ? rw : rw - 12, 13, CT_UI_P_BANNER);  // the setting pointed at
  rbText(rx + (nar ? 8 : 12), 12, nar ? rw - 16 : rw - 36, nar ? 7 : 8, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, rbWord(rbAjuste[cur].key, rbAjuste[cur].nome));
  CtUiMPanel(rx, 27, rw, nar ? 47 : 38, CT_UI_P_MESSAGE);
  rbWrap(rx + (nar ? 5 : 8), 31, nar ? rw - 6 : rw - 12, nar ? 6 : 7, nar ? 10 : 11, nar ? 4 : 3, CT_UI_C_NORMAL, rbWord(rbAjuste[cur].kd, rbAjuste[cur].dica));
  static const char* const bk[6] = { "menu.ajustes.botao.confirmar", "menu.ajustes.botao.cancelar", "menu.ajustes.botao.menu",
                                     "menu.ajustes.botao.correr", "menu.ajustes.botao.mapa", "menu.ajustes.botao.teleporte" };
  static const char* const bn[6] = { "Confirmar", "Cancelar", "Menu", "Correr", "Mapa", "Trocar grupo" };
  CtUiMPanel(rx, 76, 88, 12, CT_UI_P_BANNER);                  // who does what on the pad
  rbText(rx + (nar ? 8 : 12), 78, 68, 7, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, rbWord("menu.rebirth.botoes", "Bot\xC3\xB5" "es"));
  CtUiMPanel(rx, 93, rw, 6 * 16 + 5, CT_UI_P_MENU);
  for (int i = 0; i < 6; i++) {
    const int y = 96 + i * 16, on = edit && s->cell == 15 + i; const char a = CtMenuConfigButton(h->mem, i, 0), b = CtMenuConfigButton(h->mem, i, 1);
    CtUiMPanel(rx + 3, y, rw - 6, 15, on ? CT_UI_P_SELECT : RB_STRIP);
    if (on) CtUiMCursor(rx + 4, y + 3, CT_UI_K_ARROW);
    rbText(rx + (nar ? 11 : 15), y + 4, nar ? 64 : 72, nar ? 7 : 8, edit || c[1] ? CT_UI_C_NORMAL : CT_UI_C_DIM, CT_UI_A_LEFT, rbWord(bk[i], bn[i]));
    if (edit && a != b && !nar) { snprintf(t, sizeof t, "%c", a); rbText(rx + rw - 60, y + 4, 16, 8, CT_UI_C_DIM, CT_UI_A_CENTER, t); rbText(rx + rw - 44, y + 4, 16, 8, CT_UI_C_DIM, CT_UI_A_CENTER, "\xC2\xBB"); }
    snprintf(t, sizeof t, "%c", edit ? b : a);
    rbText(rx + rw - (nar ? 23 : 28), y + 3, 16, 10, edit && a != b ? CT_UI_C_CYAN : CT_UI_C_NORMAL, CT_UI_A_CENTER, t);
  }
  rbFooter(h, W, edit ? rbWord("menu.rebirth.dica_botoes", "Direita: trocar o bot\xC3\xA3o   B: pronto")
               : cur == CT_MENU_CONFIG_ROWS - 1 && c[1] ? rbWord("menu.rebirth.dica_controle", "A: trocar os bot\xC3\xB5" "es   Esquerda: padr\xC3\xA3o")
               : rbWord("menu.rebirth.dica_ajustes", "Esquerda e direita: mudar   B: voltar"));
}

// ---- The battle mode and the name (a new game; the name also when somebody joins) ----
static const char* rbLinha(char* out, int cap, const char* s) {   // a text of several lines as one sentence
  int n = 0; for (; s && *s && n < cap - 1; s++) out[n++] = *s == '\n' ? ' ' : *s;
  out[n] = 0; return out;
}
static void rebirthModo(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuWideNome* const p = s->name; const int lw = rbNarrow(W) ? 172 : 184, on = p->row == 1; char t[200]; (void)h; (void)fb;
  const char* const nome[2] = { CtTextoSistema("atb.ativo", "ACTIVE"), CtTextoSistema("atb.espera", "WAIT") };
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  rbText(12, 12, lw - 16, 14, CT_UI_C_NORMAL, CT_UI_A_LEFT, CtTextoSistema("atb.titulo", "Battle Mode"));
  rbText(12, 32, lw - 16, 7, CT_UI_C_CYAN, CT_UI_A_LEFT, rbLinha(t, sizeof t, CtTextoSistema("atb.subtitulo", "Active Time\nBattle ver. 2")));
  CtUiMPanel(8, 53, lw - 2, 49, CT_UI_P_MENU);
  for (int i = 0; i < 2; i++) {
    CtUiMPanel(11, 56 + i * 22, lw - 8, 21, i == on ? CT_UI_P_SELECT : CT_UI_P_COMMAND);
    if (i == on) CtUiMCursor(13, 62 + i * 22, CT_UI_K_ARROW);
    rbText(26, 61 + i * 22, lw - 40, 10, CT_UI_C_NORMAL, CT_UI_A_LEFT, nome[i]);
  }
  CtUiMPanel(0, 114, 112, 13, CT_UI_P_BANNER);
  rbText(12, 116, 88, 8, CT_UI_C_HIGHLIGHT, CT_UI_A_LEFT, nome[on]);
  CtUiMPanel(8, 132, lw - 2, 42, CT_UI_P_MESSAGE);
  rbWrap(16, 138, lw - 16, 8, 12, 3, CT_UI_C_NORMAL, rbLinha(t, sizeof t, on ? CtTextoSistema("atb.espera.texto", p->wait) : CtTextoSistema("atb.ativo.texto", p->active)));
  if (rbPicture(0)) CtUiMIcon((lw + W) / 2 + 14, 192, 168 << 8 | 0x80);
  CtUiMPanel(0, 204, rbFootW(W), 16, CT_UI_P_MESSAGE);
  rbText(12, 208, rbFootW(W) - 20, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.dica_modo", "Cima e baixo: escolher   A: confirmar"));
}
static void rebirthNome(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  const CtMenuWideNome* const p = s->name; const int lw = rbNarrow(W) ? 108 : 132, rx = lw + (rbNarrow(W) ? 10 : 16), rw = W - 8 - rx, at = p->pos < 5 ? p->pos : 4, cw = (rw - 6) / 10, top = 71, rh = 15;
  char u[8], t[200]; (void)h;
  CtUiMPanel(0, 0, lw + 30, WH, CT_UI_P_DIALOGUE);
  rbText(12, 8, 104, 12, CT_UI_C_NORMAL, CT_UI_A_LEFT, rbWord("menu.rebirth.nome", "Nome"));
  if (rbPicture(p->charId)) CtUiMIcon(lw / 2 + 4, 194, 160 << 8 | 0x80 | p->charId);
  else if (p->portrait) {                                      // (the Epoch, or no picture of the player's: the game's portrait)
    const int w = p->portrait[0], hh = p->portrait[1];
    for (int j = 0; j < hh * 2; j++) for (int i = 0; i < w * 2; i++) px(fb, lw / 2 + 4 - w + i, 104 - hh + j, p->portrait + 2 + ((size_t)(j / 2) * w + i / 2) * 3);
  }
  for (int i = 0; i < 5; i++) {                                // the letters so far
    const int x = rx + rw / 2 - 70 + i * 28;
    CtUiMPanel(x, 12, 26, 26, i == at && !p->msg ? CT_UI_P_SELECT : CT_UI_P_MENU);
    if (CtUiDecodeMenuCode(p->codes[i], u) && u[0] != ' ') CtUiMTextLiteral(x + 1, 17, 3, 16, CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
  }
  CtUiMPanel(rx, 47, rw, 14, CT_UI_P_MESSAGE);
  rbText(rx + 8, 50, rw - 12, 7, p->msg ? CT_UI_C_HIGHLIGHT : CT_UI_C_NORMAL, CT_UI_A_LEFT, rbLinha(t, sizeof t, CtTextoSistema("nome.instrucao", p->prompt)));
  CtUiMPanel(rx, top - 4, rw, 8 * rh + 7, CT_UI_P_MENU);
  for (int r = 0; r < 8; r++) for (int c = 0; c < 10; c++) {
    const int x = rx + (rw - 10 * cw) / 2 + c * cw, y = top + r * rh, on = !p->msg && r == p->gridRow && c == p->gridCol, code = p->grid[r * 10 + c];
    const int esp = !CtUiDecodeMenuCode((uint8_t)code, u) || (u[0] == ' ' && !u[1]);
    if (on) CtUiMPanel(x, y, cw - 1, rh - 1, CT_UI_P_SELECT);
    if (!esp) CtUiMTextLiteral(x + (cw - 16) / 2, y + 2, 2, 10, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, u);
    else if (r == 7) rbText(x - 1 + (cw - 24) / 2, y + 4, 24, 6, p->msg ? CT_UI_C_DIM : CT_UI_C_NORMAL, CT_UI_A_CENTER, rbWord("menu.rebirth.espaco", "Esp."));
  }
  CtUiMPanel(0, 204, rbFootW(W), 16, CT_UI_P_MESSAGE);
  rbText(12, 208, rbFootW(W) - 20, 7, CT_UI_C_NORMAL, CT_UI_A_LEFT, p->msg ? rbWord("menu.rebirth.dica_comecar", "Qualquer bot\xC3\xA3o: come\xC3\xA7" "ar")
         : rbWord("menu.rebirth.dica_nome", "A: p\xC3\xB4r a letra   B: apagar   Start: confirmar"));
}

#include "menu_wide_temas.h"
#include "menu_wide_abalone.h"

int CtMenuWideRender(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  if (!h || !h->mem || !fb || !s || !CtMenuWideWidth(W) || s->opt < 0 || s->opt > 5 || s->scroll < 0 || s->scroll > 232 || s->descId < 0 || s->descId > 255) return 0;
  const int rb = CtUiMOn() && CtMenuWideRebirth(W);
  if (s->screen < 0 || s->screen > 10 || (s->screen != 0 && s->screen != 2 && !(s->screen == 1 && CtUiMOn() && W >= 320) && !rb)) return 0;
  if ((s->screen == 6 || s->screen == 7) && !h->sram) return 0;
  if (s->screen >= 9 && (!s->name || (s->screen == 10 && (!s->name->codes || !s->name->grid)))) return 0;
  if (s->screen == 8 && (!s->shop || s->shop->sub < 1 || s->shop->sub > 8)) return 0;
  if ((s->screen == 1 || s->screen == 3) && (s->selChar < 0 || s->selChar > 6 || s->slot < 0 || s->slot > 3 || s->tab < 0 || s->tab > 2 || s->memRow < 0 || s->memScroll < 0 || s->memScroll > 8)) return 0;
  gW = W; gUi = CtUiMOn();
  if (gUi) CtUiMTarget(fb);
  background(fb);
  if (!rb && !L.ready) return 0;
  if (rb) {
    rbLabels();
    CtUiMArte(0, 0, 1, 1, CT_UI_ARTE_FUNDO, s->screen, 0);   // dica da cena de fundo para o host (nao desenha nada)
    static void (*const page[11])(const CtMenuHost*, uint8_t*, int, const CtMenuWideState*) = { rebirthMain, rebirthEquip, rebirthItem, rebirthTech,
                                                                                                              rebirthConfig, rebirthForm, rebirthSaves, rebirthSaves, rebirthShop, rebirthModo, rebirthNome };
    (CtTeUiTema() == 'R' ? page : CtTeUiTema() == 'A' ? abPages : tmPages)[s->screen](h, fb, W, s); return 1;
  }
  if (s->screen == 0) renderMain(h, fb, W, s); else if (s->screen == 1) renderEquip(h, fb, W, s); else renderItem(h, fb, W, s);
  return 1;
}
