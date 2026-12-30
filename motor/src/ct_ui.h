// ct_ui.h -- DEV09 "interface Abalone": the motor stops drawing the game's own windows and letters and describes them
// to the Abalone host (protocol TUI1, docs/TUI1.md), which draws them with the Abalone panels and font.
// Presentation only: no game rule, index, timing or input changes. Off unless TRS_UI_ABALONE=1 in an embedded session
// (TRS_EMBEDDED=1); off = the motor draws exactly as before.
//
// Coordinates are the picture's logical pixels (the TAF2 frame's lw x lh: 256x224, or the widescreen's width x 224),
// before the internal scale. Text is UTF-8. A frame's records are collected while the motor draws it and published by
// the presenter right before the frame ("ui" file in the session directory, same sequence number as the frame).
#pragma once
#include <stdint.h>

// Screen kinds (CtUiSetScreen): how the host composes. In a full-screen menu the host paints the Abalone background and
// the panels UNDER the frame (the frame's key colour 255,0,254 is transparent there) and the letters over it; on the
// field, the world map and in battle the panels and letters go over the frame.
enum { CT_UI_FIELD = 0, CT_UI_MENU = 1, CT_UI_BATTLE = 2, CT_UI_TITLE = 3 };
// Panel kinds: menu window, dialogue box, battle command window, battle message / help bar, selection bar,
// a place-name / chapter banner.
enum { CT_UI_P_MENU = 0, CT_UI_P_DIALOGUE = 1, CT_UI_P_COMMAND = 2, CT_UI_P_MESSAGE = 3, CT_UI_P_SELECT = 4, CT_UI_P_BANNER = 5, CT_UI_P_FRAME = 6,
       CT_UI_P_NOTE = 8,     // 9: the Rebirth party's panel, behind the cards, while a list is open
       CT_UI_P_MEMBERS = 9 };   // (6, 7: the Y menu's frame and divider) 8: the words under the Rebirth theme's battle lists (only that arrangement sends it)
// Text colours (the host maps them to the Abalone palette): normal, dim/disabled, highlight (the game's yellow: usable
// item / current), cyan (raised stat), title (gold), warning (red), lowered stat.
enum { CT_UI_C_NORMAL = 0, CT_UI_C_DIM = 1, CT_UI_C_HIGHLIGHT = 2, CT_UI_C_CYAN = 3, CT_UI_C_TITLE = 4, CT_UI_C_WARN = 5, CT_UI_C_LOW = 6 };
enum { CT_UI_A_LEFT = 0, CT_UI_A_RIGHT = 1, CT_UI_A_CENTER = 2 };
// Text size classes: the 8x8 menu grid, the 12-line dialogue/VWF text, large titles.
enum { CT_UI_S_MENU = 8, CT_UI_S_DIALOGUE = 12, CT_UI_S_TITLE = 16 };
enum { CT_UI_G_HP = 0, CT_UI_G_MP = 1, CT_UI_G_ATB = 2, CT_UI_G_FOE = 3,
       CT_UI_G_SKILL = 4, CT_UI_G_SKILL_FOE = 5, CT_UI_G_REWARD = 6 };   // 3: an enemy's HP, under its feet; 4, 5: a technique's name over who uses it
enum { CT_UI_K_HAND = 0, CT_UI_K_ARROW = 1, CT_UI_K_TARGET = 2, CT_UI_K_SCROLL_UP = 3, CT_UI_K_SCROLL_DOWN = 4,   // 3/4: setas de rolagem das listas (8x8, centro da caixa)
       CT_UI_K_HAND_LEFT = 5 };   // 5: a mão espelhada, que aponta para a célula à esquerda (coluna da direita na troca de grupo)

// 1.1.0 -- the new interfaces' own art (docs/TUI1.md, "Arte própria das interfaces"). Icon codes past the game's 20-2F:
// the six commands of the main menu's ribbon (plain, and +8 = the selected one), the ten Config settings, the check
// box (empty / checked) and the two ends of the speed strip. A 16x16 box at x, y (the strip ends: 16x8).
enum { CT_UI_I_FITA = 0x30, CT_UI_I_FITA_SEL = 0x38, CT_UI_I_AJUSTE = 0x40, CT_UI_I_CAIXA = 0x4A, CT_UI_I_CAIXA_ON = 0x4B,
       CT_UI_I_VELOZ = 0x4C, CT_UI_I_LENTO = 0x4D,
       CT_UI_I_EQUIPAR = 0x37, CT_UI_I_EQUIPAR_SEL = 0x3F,   // 1.1.5: Equipar (the shield) and Grupo (three heads) of the list-style Y menu
       CT_UI_I_GRUPO = 0x4E, CT_UI_I_GRUPO_SEL = 0x4F };
// Character art (record type 6): the face (the 48x48 portrait, the 16x16 head of the save screens) or the whole
// figure (the menus' standing sprite). Flag bit 0 = dimmed (a member that cannot be picked).
enum { CT_UI_ARTE_ROSTO = 0, CT_UI_ARTE_CORPO = 1, CT_UI_ARTE_FUNDO = 2 };  // FUNDO: dica da cena de fundo (v1 = screen), nao desenha arte

#define CT_UI_KEY_R 255
#define CT_UI_KEY_G 0
#define CT_UI_KEY_B 254

int  CtUiOn(void);                              // capture mode active (cached after the first call)
void CtUiFrameBegin(void);                      // start a frame: drop what an unpresented frame left
void CtUiSetSpace(int w, int h);                // the records' coordinate space (logical picture size)
void CtUiSetScreen(int kind);
// The frame's screen brightness (0-15, the game's INIDISP) for the records: the Abalone dims panels and letters with the
// picture (the flee / defeat / end-of-battle fades). 15 at every frame's start; the field box queue applies its own.
void CtUiSetBrilho(int b);                   // CT_UI_FIELD / MENU / BATTLE / TITLE for this frame
void CtUiPanel(int x, int y, int w, int h, int kind, int alpha);       // alpha 0-255 (255 = opaque)
// A run of text whose top-left cell is (x, y). cells = the width the layout gives it, in 8-px cells (0 = free).
// Menu-grid text aligned left is cut at every two or more blanks into separate texts, each at its own cell, trimmed.
// With the game text table (CT_TEXTO_JOGO, texto_jogo.h) a piece that is a known English text of the game goes out in
// PT; anything else goes out as it came.
void CtUiText(int x, int y, int cells, int size, int color, int align, const char* utf8);
// Literal user-entered text: no translation, splitting, or joining with neighboring records.
void CtUiTextLiteral(int x, int y, int cells, int size, int color, int align, const char* utf8);
enum { CT_UI_T_CAPS = 1, CT_UI_T_FALANTE = 2 };   // text v1 bits: 1 = capitals, spaced out (the Abalone menus' small
                                                   // headings); 2 = a dialogue line that opens with its speaker's name
// A dialogue line "Name: words": v2 = the characters of "Name:" in the whole line, typed or not yet. A host that draws
// the name apart (the Rebirth theme) uses it; the text itself is unchanged, so any other host draws the line as always.
void CtUiTextFalante(int x, int y, int cells, int size, int color, int align, const char* utf8, int nomeChars);
void CtUiHeading(int x, int y, int cells, int size, int color, int align, const char* utf8);
// The kind of text a front is drawing now (CT_TXT_ITEM, CT_TXT_TECNICA, CT_TXT_INIMIGO...; -1 none): when one English
// text has two PT (an item and a tech with the same name) this one wins. Reset at every frame. Glyphs keep the value
// they were drawn with.
void CtUiPreferir(int cat);
// The same from the game's own encodings: menu-font codes (A0-B9 A-Z, BA-D3 a-z, D4-DD 0-9, punctuation, 80-97 the
// PT-BR accented letters, EF/FF space; icons 20-2F become CtUiIcon and a blank cell, an unknown code a blank cell).
void CtUiTextMenuCodes(int x, int y, int cells, int size, int color, int align, const uint8_t* codes, int n);
// One 8x8 menu glyph at (x, y). Consecutive glyphs of one row and colour merge into one text run when published, so a
// renderer that draws letter by letter needs no other change.
void CtUiGlyph(int x, int y, int code, int color);
void CtUiCursor(int x, int y, int kind);
// An enemy's gauge (CT_UI_G_FOE): HP left, the HP just lost (trail, 0-255 of the bar), its turn filling (0-255) and,
// when it is the target, its name (NULL = none; the game text table translates it), with the HP in digits if `digits`.
// max = 0: the HP is not known yet, and the host writes a "?" there.
// A technique's name (Rebirth theme): centred on x, its line at y; foe = an enemy's; alpha 0-255.
void CtUiSkillName(int x, int y, int foe, int alpha, const char* name);
void CtUiReward(int x, int y, int w, int h, int kind, int alpha, const char* words);   // a row of the pile of rewards
void CtUiFoeGauge(int x, int y, int w, int h, int hp, int max, int trail, int turn, const char* name, int digits);
void CtUiGauge(int x, int y, int w, int h, int value, int max, int kind);
void CtUiHpGauge(int x, int y, int w, int h, int hp, int max, int trail);   // uma barra de HP da equipe com o rastro do dano recente (r->b), como CtUiFoeGauge
// The host asks for its own art (never on by default; both need CtUiOn()):
int  CtUiIconesNovos(void);     // TRS_UI_ICONES=1: the menus' picture icons go as icon records (CT_UI_I_*), not pixels
// The faces beside a name in the Rebirth interface: the host's own pictures (the new portraits on, and a digit per charId
// in TRS_UI_PERSONAGENS) or, without them, the game's portraits, handed to it once in the session file "rostos" (p = the seven, [w][h] + RGB).
void CtUiRostosPublicar(const uint8_t* const* p);
int  CtUiRosto(int charId);     // 1 = the host has this one's face
int  CtUiRetratosNovos(void);   // TRS_UI_RETRATOS=1: portraits and standing figures go as character-art records
void CtUiArte(int x, int y, int w, int h, int kind, int charId, int flags);   // record type 6 (CT_UI_ARTE_*)
void CtUiIcon(int x, int y, int icon);          // the game's icon code (20-2F: weapon/armour/helmet/accessory/star...)
// The world's minimap for a host that draws it (the Rebirth theme): the areas seen (`mask`: 64 bytes a row, a 32-pixel
// area each), the player's place in world pixels, mode 1 = small, 2 = the whole map. Discovery only, as the picture's own.
void CtUiMapa(const uint8_t mask[4096], unsigned px, unsigned py, int mode, int terreno);   // terreno: the serial of the session's "world-map", 0 = none
// The party while the player stands still in the field or the world, for a host that draws it (the Rebirth theme):
// one record per seated member, from the character sheets and the party list in `mem` (the 128 KB of work RAM).
void CtUiTroca(int x, int y, int w, int code);   // the Rebirth battle's strip over the list: who Left / Right goes to (ct_ui_b.c)
void CtUiEquipe(const uint8_t* mem, const char* (*nameOf)(int));
// Decode helpers (UTF-8 out, NUL-terminated; return length).
int  CtUiDecodeMenuCode(int code, char out[8]);  // one menu-font code; 0 = not a letter (icon/control)
int  CtUiDecodeVwfCode(int code, char out[8]);   // one dialogue-font code (ASCII + F4-FE accents)
int  CtUiTypedLine(const char* full, int n, char* out, int cap);   // 1.1.0: the visible share of a typed description
int  CtUiDescLine(const char* full, int n, char* out, int cap);    // the same, and the whole line once typed: ready to draw, already translated
// Seal the game frame's records (called once per game frame, before its presents): from then on every present of
// that frame publishes the same list, until the next seal. Without a seal CtUiWrite publishes and clears as it goes.
void CtUiSeal(void);
// The screen kind of the frame being presented (the sealed one, else the one being collected).
int  CtUiTelaAtual(void);
void CtUiGrava(void);                           // CT_GRAVA_UI (gravação de vídeo)
// Publish the sealed records (or, unsealed, the ones collected so far) as "ui" (atomic) with this sequence number.
// Called by the presenter right before the frame.
int  CtUiWrite(uint32_t seq);
// Records collected so far in this frame (tests).
int  CtUiCount(void);
