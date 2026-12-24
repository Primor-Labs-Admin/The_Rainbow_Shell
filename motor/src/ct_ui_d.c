// ct_ui_d.c -- DEV09 frente D: helpers of the field's TUI1 records (ct_ui_d.h). Code written for this project.
#include "ct_ui_d.h"
#include "ct_ui.h"
#include "texto_jogo.h"
#include "tables/menu_loader.h"   // the loader's chapter / era strings (the VWF field it draws them in)
#include <stdio.h>
#include <string.h>

static int putCp(char* out, int o, int cap, unsigned cp) {
  char u[8]; int k;
  if (cp < 0x80) { u[0] = (char)cp; k = 1; }
  else if (cp < 0x800) { u[0] = (char)(0xC0 | cp >> 6); u[1] = (char)(0x80 | (cp & 0x3F)); k = 2; }
  else { u[0] = (char)(0xE0 | cp >> 12); u[1] = (char)(0x80 | ((cp >> 6) & 0x3F)); u[2] = (char)(0x80 | (cp & 0x3F)); k = 3; }
  if (o + k >= cap) return o;
  memcpy(out + o, u, (size_t)k);
  return o + k;
}
static int putStr(char* out, int o, int cap, const char* s, int k) {
  if (k <= 0 || o + k >= cap) return o;
  memcpy(out + o, s, (size_t)k);
  return o + k;
}

int CtUiDTextoCaixa(const char* s, int n, char* out, int cap) {
  int o = 0;
  if (!out || cap <= 0) return 0;
  for (int i = 0; s && i < n; i++) {
    unsigned c = (unsigned char)s[i];
    if (c == '"') { o = putCp(out, o, cap, 0x201C); continue; }   // the field font's '"' is the opening quote (CT E1)
    if (c >= 0x20 && c < 0x7F) { o = putCp(out, o, cap, c); continue; }
    if (c >= 0xA0) { char u[8]; int k = CtUiDecodeVwfCode((int)c, u); o = putStr(out, o, cap, u, k); }
    // (TB_IND 0x02, the breaks and any other control byte: not text)
  }
  out[o] = 0;
  return o;
}

// Decodes one UTF-8 sequence; returns its length (1 on a bad byte, which is skipped by the callers).
static int utf8Next(const unsigned char* p, int n, unsigned* cp) {
  if (p[0] < 0x80) { *cp = p[0]; return 1; }
  if ((p[0] & 0xE0) == 0xC0 && n >= 2) { *cp = ((unsigned)(p[0] & 0x1F) << 6) | (p[1] & 0x3F); return 2; }
  if ((p[0] & 0xF0) == 0xE0 && n >= 3) { *cp = ((unsigned)(p[0] & 0x0F) << 12) | ((unsigned)(p[1] & 0x3F) << 6) | (p[2] & 0x3F); return 3; }
  if ((p[0] & 0xF8) == 0xF0 && n >= 4) { *cp = 0xFFFD; return 4; }
  *cp = 0xFFFD; return 1;
}
int CtUiDTextoAsset(const char* s, int n, char* out, int cap) {
  int o = 0;
  if (!out || cap <= 0) return 0;
  const unsigned char* p = (const unsigned char*)s;
  for (int i = 0; s && i < n; ) {
    unsigned cp; int k = utf8Next(p + i, n - i, &cp);
    if (cp >= 0xE000 && cp <= 0xE0FF) {                       // the font's own codes (texto_nativo: U+E0F4-E0FE)
      char u[8]; int m = CtUiDecodeVwfCode((int)(cp & 0xFF), u); o = putStr(out, o, cap, u, m);
    } else if (cp == 0xFFFD || (cp < 0x20 && cp != '\n')) {
      /* a bad byte, a name marker or a control code: not text */
    } else if (cp < 0x80) o = putCp(out, o, cap, cp);
    else o = putStr(out, o, cap, s + i, k);
    i += k;
  }
  out[o] = 0;
  return o;
}
int CtUiDTextoMenu(const char* s, char* out, int cap) {
  int o = 0;
  if (!out || cap <= 0) return 0;
  for (; s && *s; s++) {
    unsigned c = (unsigned char)*s;
    if (c >= 0x20 && c < 0x7F) o = putCp(out, o, cap, c);
    else if (c >= 0x80) { char u[8]; int k = CtUiDecodeMenuCode((int)c, u); o = putStr(out, o, cap, u, k); }
  }
  out[o] = 0;
  return o;
}
int CtUiDModelo(const char* tpl, const char* chave, const char* val, char* out, int cap) {
  char k[40]; int o = 0;
  if (!out || cap <= 0) return 0;
  snprintf(k, sizeof k, "{%s}", chave ? chave : "");
  size_t kn = strlen(k), vn = val ? strlen(val) : 0;
  for (const char* p = tpl ? tpl : ""; *p; ) {
    if (!strncmp(p, k, kn)) { o = putStr(out, o, cap, val, (int)vn); p += kn; continue; }
    if (o + 1 < cap) out[o++] = *p;
    p++;
  }
  out[o] = 0;
  return o;
}
int CtUiDPrefixo(const char* s, int nchars) {
  int i = 0;
  if (!s) return 0;
  while (s[i] && nchars > 0) { i++; while ((s[i] & 0xC0) == 0x80) i++; nchars--; }
  return i;
}
int CtUiDCaracteres(const char* s) {
  int n = 0;
  for (; s && *s; s++) if ((*s & 0xC0) != 0x80) n++;
  return n;
}
int CtUiDFalante(const char* s, int n) {
  int blanks = 0;
  for (int i = 0; s && i < n && i < 24; i++) {
    unsigned c = (unsigned char)s[i];
    if (c == ':') {
      if (i == 0 || s[i - 1] == ' ' || i + 1 >= n || s[i + 1] != ' ') return 0;
      for (int k = i + 2; k < n; k++) if ((unsigned char)s[k] > ' ') return i + 1;
      return 0;
    }
    int letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0xA0;
    if (i == 0 && (!letter || (c >= 'a' && c <= 'z'))) return 0;
    if (c == ' ') { if (++blanks > 3) return 0; }
    else if (!letter && !(c >= '0' && c <= '9') && c != '.' && c != '-' && c != '\'') return 0;
  }
  return 0;
}
char* CtUiDApara(char* s) {
  if (!s) return s;
  while (*s == ' ') s++;
  size_t n = strlen(s);
  while (n > 0 && s[n - 1] == ' ') s[--n] = 0;
  return s;
}

// ---- The loader's chapter titles and era names (the table's index: C2/D27C's chapter, FF/D396's era) ----
// The words come from the Idioma tables: CtTextoJogo(CT_TXT_CAPITULO) for a chapter, else the SISTEMA keys of
// sistema_campo.tsv ("capitulo.N", "capitulo.vazio", "era.N"; CT_TXT_ERA holds the loader's era names -- Presente,
// Idade Média... -- and wins over the SISTEMA keys). The fallback is the game's own string, the one menu.c
// hands the VWF (from the player's data, its centring spaces cut): with no table the record says what the box said.
static const char* textoDaTabela(const char* s, char* buf, int cap) {
  if (!s) { buf[0] = 0; return buf; }
  CtUiDTextoCaixa(s, (int)strlen(s), buf, cap);
  char* a = CtUiDApara(buf);
  if (a != buf) memmove(buf, a, strlen(a) + 1);
  return buf;
}
const char* CtUiDCapitulo(int idx) {
  static char ing[CT_LOADER_CHAPTERS][64];
  if (idx < 0 || idx >= CT_LOADER_CHAPTERS) return NULL;
  const char* t = CtTextoJogo(CT_TXT_CAPITULO, idx);
  if (t && *t) return t;
  char k[24];
  if (idx == CT_LOADER_CHAPTERS - 1) snprintf(k, sizeof k, "capitulo.vazio"); else snprintf(k, sizeof k, "capitulo.%d", idx);
  return CtTextoSistema(k, textoDaTabela(ctLoaderChapter[idx], ing[idx], (int)sizeof ing[idx]));
}
const char* CtUiDEra(int idx) {
  static char ing[8][32];
  if (idx < 0 || idx > 7) return NULL;
  const char* t = CtTextoJogo(CT_TXT_ERA, idx);      // the Idioma table's era names (the loader's: Presente...)
  if (t && *t) return t;
  char k[16]; snprintf(k, sizeof k, "era.%d", idx);
  return CtTextoSistema(k, textoDaTabela(ctLoaderEra[idx], ing[idx], (int)sizeof ing[idx]));
}

// The index of a loader string as menu.c hands it to the VWF (CtMenuLoaderChapter / CtMenuLoaderEra): -1 = another text.
int CtUiDCapituloDe(const char* s) {
  for (int k = 0; s && k < CT_LOADER_CHAPTERS; k++)
    if (ctLoaderChapter[k] && (s == ctLoaderChapter[k] || !strcmp(s, ctLoaderChapter[k]))) return k;
  return -1;
}
int CtUiDEraDe(const char* s) {
  for (int k = 0; s && k < 8; k++) if (ctLoaderEra[k] && (s == ctLoaderEra[k] || !strcmp(s, ctLoaderEra[k]))) return k;
  return -1;
}

// ---- The box queue ----
#define FILA_MAX 64
typedef struct { uint8_t type, a, b, c; int16_t x, y, w, h, nome; char text[192]; } Item;
static Item g_fila[FILA_MAX]; static int g_nfila;
static Item* novo(int type) {
  if (!CtUiOn() || g_nfila >= FILA_MAX) return NULL;
  Item* it = &g_fila[g_nfila++]; memset(it, 0, sizeof *it); it->type = (uint8_t)type; return it;
}
void CtUiDFilaPainel(int x, int y, int w, int h, int kind, int alpha) {
  Item* it = novo(1); if (!it) return;
  it->a = (uint8_t)kind; it->b = (uint8_t)(alpha < 0 ? 0 : alpha > 255 ? 255 : alpha);
  it->x = (int16_t)x; it->y = (int16_t)y; it->w = (int16_t)w; it->h = (int16_t)h;
}
void CtUiDFilaTexto(int x, int y, int cells, int size, int color, int align, const char* utf8) {
  CtUiDFilaTextoFalante(x, y, cells, size, color, align, utf8, 0);
}
void CtUiDFilaTextoFalante(int x, int y, int cells, int size, int color, int align, const char* utf8, int nomeChars) {
  if (!utf8 || !*utf8) return;
  Item* it = novo(2); if (!it) return;
  it->a = (uint8_t)size; it->b = (uint8_t)color; it->c = (uint8_t)align;
  it->x = (int16_t)x; it->y = (int16_t)y; it->w = (int16_t)cells; it->nome = (int16_t)nomeChars;
  snprintf(it->text, sizeof it->text, "%s", utf8);
}
void CtUiDFilaCursor(int x, int y, int kind) {
  Item* it = novo(3); if (!it) return;
  it->a = (uint8_t)kind; it->x = (int16_t)x; it->y = (int16_t)y;
}
void CtUiDFilaLimpar(void) { g_nfila = 0; }
int CtUiDFilaContagem(void) { return g_nfila; }
void CtUiDFilaPublicar(int bright) {
  if (bright > 15) bright = 15;
  for (int i = 0; i < g_nfila && bright > 0; i++) {
    const Item* it = &g_fila[i];
    if (it->type == 1) CtUiPanel(it->x, it->y, it->w, it->h, it->a, it->b * bright / 15);
    else if (bright < 8) continue;                     // (a picture darker than half shows no letters)
    else if (it->type == 2) CtUiTextFalante(it->x, it->y, it->w, it->a, it->b, it->c, it->text, it->nome);
    else if (it->type == 3) CtUiCursor(it->x, it->y, it->a);
  }
  g_nfila = 0;
}
