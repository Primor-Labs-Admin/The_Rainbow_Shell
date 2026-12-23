#include "texto_jogo.h"
#include "idioma.h"
#include "ct_abalone_window.h"
#include "ct_ui_missoes.h"
// menu_wide.c -- see menu_wide.h. The Rainbow Shell, "menus_amplos": the X menu across the whole widescreen picture.
// Everything drawn here is the layout's own (panels, bars, the font, the icons) except what the game itself shows in
// its menu at run time: the party's field sprites, the item names, categories and descriptions, the menu's own labels
// (all read from the player's data, so a translation mod reaches them), and the item-type glyphs of the menu font.
#include "menu_wide.h"
#include "sprite_png.h"
#include "ct_ui.h"
#include "ct_ui_m.h"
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
  int tried, ready;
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
  long n = 0; uint8_t* txt = readFile(p, &n);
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
  if (!L.tried) { L.tried = 1; L.ready = L.dir[0] && loadLayout(); }
  return L.ready;
}
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Only loaded resources: no call to the lazy loader or filesystem. Hash text
 * as read before parsing (including comments), and the actual decoded art. */
int CtMenuWideResourceDigest(uint8_t out[32]){
  if(!out)return 0;memset(out,0,32);
  uint8_t b[12+32+32+32+6*76]={0};memcpy(b,"TRSMNU01",8);
  if(!L.dir[0]){CtTeSha256(b,12,out);return 1;}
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
int CtMenuWideWidth(int hostW) {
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

// ---------------------------------------------------------------- Missões (1.1.1)
// The seventh tab (ct_ui_missoes.h): its name and hint in the player's language (the Idioma catalogue's, else these),
// and its icon, a scroll -- own art written for this project, in the layout's own colours (k = sombra, w = texto,
// g = ouro, m = the rainbow's third colour, as the six icons of the published layout are drawn), so a layout with
// other colours recolours it too. The layout format is unchanged (six labels, six icons).
static const char* const kMissoesIcone[16] = {
  "................",
  ".kkkkkkkkkkkkkk.",
  "kwwwwwwwwwwwwwwk",
  "kwkkkkkkkkkkkkwk",
  ".kkggggggggggkk.",
  "..kggkkkkkkggk..",
  "..kggggggggggk..",
  "..kggkkkkkgggk..",
  "..kggggggggggk..",
  "..kggkkkkggmmk..",
  "..kggggggggmmk..",
  ".kkggggggggggkk.",
  "kwkkkkkkkkkkkkwk",
  "kwwwwwwwwwwwwwwk",
  ".kkkkkkkkkkkkkk.",
  "................" };
static const char* missoesRotulo(void) {
  return CtTextoSistema("menu.missoes", CtIdioma() == CT_IDIOMA_PT ? "Missões" : "Quests");
}
static const char* missoesDica(void) {
  return CtTextoSistema("menu.missoes.dica", CtIdioma() == CT_IDIOMA_PT ? "A: missões e diário de aventura"
                                                                         : "A: quests and adventure journal");
}
static void missoesIcone(uint8_t* fb, int x, int y) {
  if (vecIcon()) { iconRec(gIconOn ? CT_UI_I_MISSOES_SEL : CT_UI_I_MISSOES, x, y); return; }
  const uint8_t* m = L.nArco > 2 ? L.arco[2] : L.cor[C_USAVEL];
  for (int yy = 0; yy < 16; yy++) for (int xx = 0; xx < 16; xx++) {
    char c = kMissoesIcone[yy][xx];
    const uint8_t* col = c == 'k' ? L.cor[C_SOMBRA] : c == 'w' ? L.cor[C_TEXTO] : c == 'g' ? L.cor[C_OURO] : c == 'm' ? m : NULL;
    if (col) px(fb, x + xx, y + yy, col);
  }
}

// ---------------------------------------------------------------- the screens
// The ribbon's bar: the six options, or seven with Missões (missoesAba 1, or 2 = the cursor on it) between Grupo and
// Salvar. sel = the ROM's option.
static void optionsBar(uint8_t* fb, int W, int sel, int missoesAba) {
  Box b = boxOf(&L.opcoes, W);
  int n = missoesAba ? CT_MISSOES_N : 6, gap = 4, tw = (b.x1 - b.x0 - gap * (n - 1)) / n;
  for (int k = 0; k < n; k++) {
    int i = missoesAba ? CtMissoesOpcao(k) : k;      // the option this tab stands for (-1 = Missões)
    int on = i < 0 ? missoesAba == 2 : (i == sel && missoesAba != 2);
    Box t = { b.x0 + k * (tw + gap), b.y0, b.x0 + k * (tw + gap) + tw, b.y1 };
    panel(fb, t, on, on); gIconOn = on;
    // the icon above, the name below (a tall bar), or side by side when the bar is short
    const char* rot = i < 0 ? missoesRotulo() : L.rotulo[i];
    int temIcone = i < 0 || IC_OK(i), iw0 = i < 0 ? 16 : temIcone ? IC_W(i) : 0, ih0 = i < 0 ? 16 : temIcone ? IC_H(i) : 0;
    int lw = txtWidth(rot, 0), ih = ih0, cx = (t.x0 + t.x1) / 2;
    const uint8_t* col = on ? L.cor[C_OURO] : L.cor[C_TEXTO];
    if (t.y1 - t.y0 >= ih + 16) {
      int y = t.y0 + (t.y1 - t.y0 - ih - 11) / 2;
      if (i < 0) missoesIcone(fb, cx - 8, y); else if (IC_OK(i)) icon(fb, i, cx - IC_W(i) / 2, y);
      int x = cx - lw / 2; if (x < t.x0 + 3) x = t.x0 + 3;
      txt(fb, rot, 0, x, y + ih + 3, col, t.x1 - 2);
    } else {
      int iw = temIcone ? iw0 + 3 : 0, x = (t.x0 + t.x1 - lw - iw) / 2, cy = (t.y0 + t.y1) / 2;
      if (x < t.x0 + 3) x = t.x0 + 3;
      if (i < 0) missoesIcone(fb, x, cy - ih / 2); else if (IC_OK(i)) icon(fb, i, x, cy - ih / 2);
      txt(fb, rot, 0, x + iw, cy - 4, col, t.x1 - 2);
    }
  }
}
static void partyCards(const CtMenuHost* h, uint8_t* fb, Box b, int hiChar, int hiSlot) {
  int gap = 4, ch = (b.y1 - b.y0 - 2 * gap) / 3;
  for (int s = 0; s < 3; s++) {
    Box c = { b.x0, b.y0 + s * (ch + gap), b.x1, b.y0 + s * (ch + gap) + ch };
    CtMenuPanel p; int on = h->mem && CtMenuPanelData(h->mem, s, &p);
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
    if (hi && hiSlot >= 0) marker(fb, c.x0 - 2, (c.y0 + c.y1) / 2, L.cor[C_OURO]);
  }
}
static void timeGold(const CtMenuHost* h, uint8_t* fb, Box b) {
  panel(fb, b, 0, 0);
  const uint8_t* m = h->mem; if (!m) return;
  int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402];
  if (m[0x406]) { hh = 99; mm = 59; }
  int gold = m[0x2C53] | (m[0x2C54] << 8) | (m[0x2C55] << 16);
  char lt[48], lg[48], v[48]; gameLabel(h, 0x02, 0, "TIME", lt, sizeof lt); gameLabel(h, 0x02, 1, "G", lg, sizeof lg);
  // DEV08: the game's own label is "TIME"; with the Portuguese catalogue selected, say it in Portuguese.
  if (CtIdioma() == CT_IDIOMA_PT && !strcmp(lt, "TIME")) snprintf(lt, sizeof lt, "Tempo");
  int cy = (b.y0 + b.y1) / 2 - 4;
  int x = b.x0 + 8; x += txt(fb, lt, 1, x, cy, L.cor[C_FRACO], 0) + 6;
  snprintf(v, sizeof v, "%02d:%02d", hh, mm); txt(fb, v, 0, x, cy, L.cor[C_TEXTO], 0);
  snprintf(v, sizeof v, "%d", gold);
  int gw = txtWidth(lg, 1); txt(fb, lg, 1, b.x1 - 8 - gw, cy, L.cor[C_OURO], 0);
  txtR(fb, v, 0, b.x1 - 12 - gw, cy, L.cor[C_TEXTO]);
}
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
static void previewItems(const CtMenuHost* h, uint8_t* fb, Box b, int scroll) {
  int ids[0xF2], cnts[0xF2]; CtMenuInventory(h->mem, ids, cnts, 0xF2);
  int rh = 12, rows = (b.y1 - b.y0 - 26) / rh;
  for (int r = 0; r < rows && scroll + r < 0xF2; r++) itemRow(h, fb, ids[scroll + r], cnts[scroll + r], b.x0 + 10, b.x1 - 10, b.y0 + 22 + r * rh);
}
static void previewStats(const CtMenuHost* h, uint8_t* fb, Box b, int charId) {
  if (!h->mem || charId < 0) return;
  const uint8_t* sh = h->mem + 0x2600 + (size_t)(charId & 7) * 0x50;
  int colW = (b.x1 - b.x0 - 20) / 2;
  for (int i = 0; i < 7; i++) {
    int x = b.x0 + 10 + (i % 2) * colW, y = b.y0 + 22 + (i / 2) * 13;
    txt(fb, L.atrib[i], 0, x, y, L.cor[C_FRACO], x + colW - 30);
    char v[8]; snprintf(v, sizeof v, "%d", sh[0x36 + i]); txtR(fb, v, 0, x + colW - 12, y, L.cor[C_TEXTO]);
  }
}


// ---------------------------------------------------------------- the Y menu, list on the left (23/12)
// What the player asked for: the six options as a vertical list on the left, and on the right the place of the header
// (hint, clock, gold) over one card per party member (figure, name, level, EXP, equipped items, HP, MP) -- the same
// frame the other new interfaces use. Only the picture: the cursor, the options and the RAM are the game's. The
// colours are the interface's own (with the Abalone drawing, panels and text classes are painted by the host's theme).
static void cardOcto(const CtMenuHost* h, uint8_t* fb, Box c, const CtMenuPanel* p, int lead) {
  panel(fb, c, 0, 0);
  const uint8_t* sh = h->mem + 0x2600 + (size_t)(p->charId & 7) * 0x50;
  int cw = c.x1 - c.x0, cx = (c.x0 + c.x1) / 2, x0 = c.x0 + 6, x1 = c.x1 - 6;
  // the figure: the new portrait when asked for, else the field sprite (standing on the line under it)
  int fy0 = c.y0 + 5, fy1 = c.y0 + 60;
  if (gUi && p->charId < 7 && CtUiRetratosNovos()) CtUiMArte(cx - 24, fy0 + 3, 48, 48, CT_UI_ARTE_ROSTO, p->charId, 0);
  else sprite(h, fb, p->charId, cx, fy1 - 6);
  int y = fy1 + 4;
  const char* lNv = gUi ? CtTextoSistema("menu.grupo.nivel", L.nv) : L.nv;
  char s1[32]; snprintf(s1, sizeof s1, "%s %d", lNv, p->lv);
  int lw = txtWidth(s1, 0);
  txt(fb, p->name ? p->name : "", 1, x0, y, lead ? L.cor[C_OURO] : L.cor[C_TEXTO], x1 - lw - 3);
  txtR(fb, s1, 0, x1, y, L.cor[C_FRACO]);
  y += 13;
  // EXP: the total, then what is missing for the next level
  int xp = sh[0x13] | (sh[0x14] << 8) | (sh[0x15] << 16), nx = sh[0x2B] | (sh[0x2C] << 8);
  char nb[24];
  txt(fb, "EXP", 0, x0, y, L.cor[C_FRACO], 0);
  snprintf(nb, sizeof nb, "%d", xp); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]); y += 10;
  txt(fb, ptEn("Próx."), 0, x0, y, L.cor[C_FRACO], 0);
  snprintf(nb, sizeof nb, "%d", nx); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]); y += 13;
  // the four equipped items (weapon, helm, armour, accessory): the type icon and the name
  int ids[4] = { sh[0x29], sh[0x27], sh[0x28], sh[0x2A] };
  for (int k = 0; k < 4; k++, y += 10) {
    int ic = CtMenuItemIconCode(ids[k]);
    if (ic) gameGlyph(h, fb, ic, x0, y);
    char nm[32]; nm[0] = 0;
    if (ids[k]) CtMenuItemName(h->rom, h->romLen, ids[k], nm, sizeof nm);
    if (nm[0]) txt(fb, nm, 1, x0 + 11, y, L.cor[C_TEXTO], x1);
    else txt(fb, "-", 0, x0 + 11, y, L.cor[C_FRACO], x1);
  }
  y += 3;
  // HP and MP: label and numbers, the bar under them
  const char* lPv = gUi ? CtTextoSistema("menu.grupo.hp", L.pv) : L.pv;
  const char* lPm = gUi ? CtTextoSistema("menu.grupo.mp", L.pm) : L.pm;
  for (int k = 0; k < 2; k++) {
    int v = k ? p->mp : p->hp, vm = k ? p->mpMax : p->hpMax;
    txt(fb, k ? lPm : lPv, 0, x0, y, L.cor[C_FRACO], 0);
    snprintf(nb, sizeof nb, "%d/%d", v, vm); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]);
    bar(fb, x0, y + 10, x1 - x0, v, vm, k ? L.cor[C_BARRA_PM] : L.cor[C_BARRA_PV]);
    y += 18;
  }
}
// The 4:3 picture (256 wide): the list is narrower and each party member is a row (the figure at the left, the name,
// level, EXP, HP and MP at the right); the equipment is in Equip. Same colours, same records as the wide cards.
static void cardOctoRow(const CtMenuHost* h, uint8_t* fb, Box c, const CtMenuPanel* p, int lead) {
  panel(fb, c, 0, 0);
  const uint8_t* sh = h->mem + 0x2600 + (size_t)(p->charId & 7) * 0x50;
  int x0 = c.x0 + 40, x1 = c.x1 - 6, y = c.y0 + 5, fx = c.x0 + 21;
  if (gUi && p->charId < 7 && CtUiRetratosNovos()) CtUiMArte(fx - 16, c.y0 + 8, 32, 32, CT_UI_ARTE_ROSTO, p->charId, 0);
  else sprite(h, fb, p->charId, fx, c.y1 - 10);
  const char* lNv = gUi ? CtTextoSistema("menu.grupo.nivel", L.nv) : L.nv;
  char s1[32], nb[24]; snprintf(s1, sizeof s1, "%s %d", lNv, p->lv);
  int lw = txtWidth(s1, 0);
  txt(fb, p->name ? p->name : "", 1, x0, y, lead ? L.cor[C_OURO] : L.cor[C_TEXTO], x1 - lw - 3);
  txtR(fb, s1, 0, x1, y, L.cor[C_FRACO]);
  y += 11;
  int xp = sh[0x13] | (sh[0x14] << 8) | (sh[0x15] << 16);
  txt(fb, "EXP", 0, x0, y, L.cor[C_FRACO], 0);
  snprintf(nb, sizeof nb, "%d", xp); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]); y += 11;
  const char* lPv = gUi ? CtTextoSistema("menu.grupo.hp", L.pv) : L.pv;
  const char* lPm = gUi ? CtTextoSistema("menu.grupo.mp", L.pm) : L.pm;
  for (int k = 0; k < 2; k++) {
    int v = k ? p->mp : p->hp, vm = k ? p->mpMax : p->hpMax;
    txt(fb, k ? lPm : lPv, 0, x0, y, L.cor[C_FRACO], 0);
    snprintf(nb, sizeof nb, "%d/%d", v, vm); txtR(fb, nb, 0, x1, y, L.cor[C_TEXTO]);
    bar(fb, x0, y + 9, x1 - x0, v, vm, k ? L.cor[C_BARRA_PM] : L.cor[C_BARRA_PV]);
    y += 15;
  }
}
static void renderMainOcto(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  int lead = h->mem ? (h->mem[0x2980] & 7) : 0;
  const int narrow = W < 320;
  int lw = W * 22 / 100; if (lw < 84) lw = 84; if (lw > 112) lw = 112;
  if (narrow) lw = 70;
  Box list = { 6, 6, 6 + lw, WH - 6 };
  panel(fb, list, 0, 0);
  int rh = (list.y1 - list.y0 - 10) / 6;
  for (int i = 0; i < 6; i++) {
    int y = list.y0 + 5 + i * rh, on = i == s->opt;
    Box r = { list.x0 + 4, y, list.x1 - 4, y + rh - 1 };
    if (on) panel(fb, r, 1, 1);
    int ih = IC_OK(i) ? IC_H(i) : 0, cy = y + (rh - 1) / 2;
    gIconOn = on;
    if (IC_OK(i)) icon(fb, i, r.x0 + 7, cy - ih / 2);
    txt(fb, L.rotulo[i], 0, r.x0 + 7 + (IC_OK(i) ? IC_W(i) + 5 : 0), cy - 4, on ? L.cor[C_OURO] : L.cor[C_TEXTO], r.x1 - 3);
    if (on) marker(fb, r.x0 + 2, cy, L.cor[C_OURO]);
  }
  // the header: the hint of the option under the cursor, the clock and the gold
  Box hd = { list.x1 + 4, 6, W - 6, 30 };
  panel(fb, hd, 0, 0);
  const uint8_t* m = h->mem;
  int hh = m[0x405] * 10 + m[0x404], mm = m[0x403] * 10 + m[0x402];
  if (m[0x406]) { hh = 99; mm = 59; }
  int gold = m[0x2C53] | (m[0x2C54] << 8) | (m[0x2C55] << 16);
  char lt[48], lg[48], v[48]; gameLabel(h, 0x02, 0, "TIME", lt, sizeof lt); gameLabel(h, 0x02, 1, "G", lg, sizeof lg);
  if (CtIdioma() == CT_IDIOMA_PT && !strcmp(lt, "TIME")) snprintf(lt, sizeof lt, "Tempo");
  int cy = (hd.y0 + hd.y1) / 2 - 4, gw = txtWidth(lg, 1);
  snprintf(v, sizeof v, "%d", gold);
  int xg = hd.x1 - 10 - gw; txt(fb, lg, 1, xg, cy, L.cor[C_OURO], 0);
  int xn = xg - 5 - txtWidth(v, 0); txt(fb, v, 0, xn, cy, L.cor[C_TEXTO], 0);
  char hm[16]; snprintf(hm, sizeof hm, "%02d:%02d", hh, mm);
  int xt = xn - 18 - txtWidth(hm, 0); txt(fb, hm, 0, xt, cy, L.cor[C_TEXTO], 0);
  int xl = xt - 4 - txtWidth(lt, 1); if (!narrow) txt(fb, lt, 1, xl, cy, L.cor[C_FRACO], 0);
  if (!narrow && L.dica[s->opt][0]) txt(fb, L.dica[s->opt], 0, hd.x0 + 10, cy, L.cor[C_FRACO], xl - 8);
  // one card per party member
  int ax0 = list.x1 + 4, ax1 = W - 6, gap = 4, cw = (ax1 - ax0 - 2 * gap) / 3;
  const int rowH = (WH - 6 - 34 - 2 * gap) / 3;
  for (int k = 0; k < 3; k++) {
    CtMenuPanel p;
    Box c = narrow ? (Box){ ax0, 34 + k * (rowH + gap), ax1, 34 + k * (rowH + gap) + rowH }
                   : (Box){ ax0 + k * (cw + gap), 34, ax0 + k * (cw + gap) + cw, WH - 6 };
    if (!CtMenuPanelData(h->mem, k, &p)) { panel(fb, c, 0, 0); continue; }
    if (narrow) cardOctoRow(h, fb, c, &p, p.charId == lead); else cardOcto(h, fb, c, &p, p.charId == lead);
  }
}

static void renderMain(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  if (s->missoesAba == 0) { renderMainOcto(h, fb, W, s); return; }
  int lead = h->mem ? (h->mem[0x2980] & 7) : 0, sel = s->selChar >= 0 ? s->selChar : lead;
  optionsBar(fb, W, s->opt, s->missoesAba);
  partyCards(h, fb, boxOf(&L.grupo, W), s->opt == 0 && s->missoesAba != 2 ? sel : -1, -1);
  Box pv = boxOf(&L.previa, W); panel(fb, pv, 0, 0);
  if (s->missoesAba == 2) {                            // Missões: its name and what A does (the diary is the host's)
    txt(fb, missoesRotulo(), 0, pv.x0 + 10, pv.y0 + 7, L.cor[C_OURO], pv.x1 - 8);
    if (CtMenuMissoesCapitulo()) txt(fb, CtMenuMissoesCapitulo(), 0, pv.x0 + 10, pv.y0 + 27, L.cor[C_TEXTO], pv.x1 - 8);
    if (CtMenuMissoesEra()) txt(fb, CtMenuMissoesEra(), 0, pv.x0 + 10, pv.y0 + 39, L.cor[C_FRACO], pv.x1 - 8);
    txt(fb, missoesDica(), 0, pv.x0 + 10, pv.y1 - 14, L.cor[C_FRACO], pv.x1 - 8);
    timeGold(h, fb, boxOf(&L.tempo, W));
    return;
  }
  txt(fb, L.rotulo[s->opt], 0, pv.x0 + 10, pv.y0 + 7, L.cor[C_OURO], pv.x1 - 8);
  if (s->opt == 1) previewItems(h, fb, pv, s->scroll);
  else if (s->opt == 0) previewStats(h, fb, pv, sel);
  if (L.dica[s->opt][0]) txt(fb, L.dica[s->opt], 0, pv.x0 + 10, pv.y1 - 14, L.cor[C_FRACO], pv.x1 - 8);
  timeGold(h, fb, boxOf(&L.tempo, W));
}

// The Items screen's top bar in the list-style Y menu: the option's icon and name, the clock and the gold (no ribbon).
static void headerItemOcto(const CtMenuHost* h, uint8_t* fb, int W) {
  Box b = boxOf(&L.opcoes, W);
  panel(fb, b, 0, 0);
  int cy = (b.y0 + b.y1) / 2, x = b.x0 + 10;
  if (IC_OK(1)) { gIconOn = 1; icon(fb, 1, x, cy - IC_H(1) / 2); x += IC_W(1) + 6; }
  txt(fb, L.rotulo[1], 0, x, cy - 4, L.cor[C_OURO], b.x1 / 2);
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
  if (s->missoesAba == 0) headerItemOcto(h, fb, W); else optionsBar(fb, W, 1, 1);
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
    fillA(fb, tx, ty0, tx + 2, ty1, L.cor[C_BARRA_FUNDO], 255); fillA(fb, tx, ty, tx + 2, ty + th, L.cor[C_BORDA], 255); }
  // the description: what the game has typed of it so far
  Box d = boxOf(&L.iDesc, W); panel(fb, d, 0, 0);
  char desc[64];
  if (vitrine() && s->descN > 0) txt(fb, ptEn("Descrição do item (texto do jogo)"), 0, d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_TEXTO], d.x1 - 8);
  else if (s->descN > 0 && CtMenuItemDescText(s->descId, desc, sizeof desc)) {
    if (s->descN < (int)strlen(desc)) desc[s->descN] = 0;
    txt(fb, desc, 1, d.x0 + 10, (d.y0 + d.y1) / 2 - 4, L.cor[C_TEXTO], d.x1 - 8);
  }
}

int CtMenuWideRender(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s) {
  if (!h || !h->mem || !fb || !s || !CtMenuWideWidth(W) || s->opt < 0 || s->opt > 5 || s->scroll < 0 || s->scroll > 232 || s->descId < 0 || s->descId > 255
      || s->missoesAba < 0 || s->missoesAba > 2) return 0;
  if (s->screen != 0 && s->screen != 2) return 0;
  gW = W; gUi = CtUiMOn();
  if (gUi) CtUiMTarget(fb);
  background(fb);
  if (s->screen == 0) renderMain(h, fb, W, s); else renderItem(h, fb, W, s);
  return 1;
}
