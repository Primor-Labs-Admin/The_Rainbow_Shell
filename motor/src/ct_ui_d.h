// ct_ui_d.h -- DEV09 frente D (diálogo, campo, mapa-múndi, placas): the field's boxes, the naming screen, the world
// map's names and the era placards as TUI1 records (docs/TUI1.md), over the public API of ct_ui.h. Only
// presentation: nothing here reads or writes the game's state.
#pragma once
#include <stdint.h>

// ---- Text conversions (all write NUL-terminated UTF-8 and return its length) ----
// The field box's bytes: ASCII, '"' the opening quote, CT codes A0-FE (F4-FE the PT accents of the fonte mod);
// TB_IND (0x02) and the control bytes are dropped.
int CtUiDTextoCaixa(const char* s, int n, char* out, int cap);
// A UTF-8 string of the assets (dialogue / place names) whose PT accents are the private-use U+E0F4..U+E0FE (the
// dialogue font's codes F4-FE): plain UTF-8, the other private-use characters dropped.
int CtUiDTextoAsset(const char* s, int n, char* out, int cap);
// A menu-font name as the menu keeps it (ASCII + the raw tiles 80-9F, the PT accented letters): plain UTF-8.
int CtUiDTextoMenu(const char* s, char* out, int cap);
// `tpl` with every `{chave}` replaced by `val`.
int CtUiDModelo(const char* tpl, const char* chave, const char* val, char* out, int cap);
// The first `nchars` characters (UTF-8 code points) of `s`: their byte length.
int CtUiDPrefixo(const char* s, int nchars);
int CtUiDCaracteres(const char* s);                    // code points in a UTF-8 string
// The speaker's name at the start of a box line ("Name: words"): the characters of "Name:", 0 = the line has none.
// One byte is one character there. A short capitalised name (up to 4 words) followed by ": " and some words.
int CtUiDFalante(const char* s, int n);
// Leading/trailing blanks cut (in place); returns the new start.
char* CtUiDApara(char* s);

// ---- Words of the field screens (SISTEMA keys of mods/idioma_textos/fontes/sistema_campo.tsv) ----
// The loader's chapter titles (0-25, 26 = the empty slot) and era names (0-7), the table's index: the Idioma tables'
// words (CtTextoJogo(CT_TXT_CAPITULO) for a chapter, else SISTEMA capitulo.N / era.N), else the game's own string.
const char* CtUiDCapitulo(int idx);
const char* CtUiDEra(int idx);
int CtUiDCapituloDe(const char* s);                    // a loader string's index (menu.c's pointers): -1 = none
int CtUiDEraDe(const char* s);

// ---- The box queue: the field box is composed before the frame's brightness is known (the fade after it dims the
// whole picture, the box included), so its records wait here and go out with the brightness (0-15). ----
void CtUiDFilaPainel(int x, int y, int w, int h, int kind, int alpha);
void CtUiDFilaTexto(int x, int y, int cells, int size, int color, int align, const char* utf8);
// The same with the line's speaker (CtUiTextFalante); nomeChars 0 = none.
void CtUiDFilaTextoFalante(int x, int y, int cells, int size, int color, int align, const char* utf8, int nomeChars);
void CtUiDFilaCursor(int x, int y, int kind);
void CtUiDFilaPublicar(int bright);                   // bright 0-15: 0 = nothing shows; panels' alpha scaled
void CtUiDFilaLimpar(void);
int  CtUiDFilaContagem(void);
