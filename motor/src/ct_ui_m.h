// ct_ui_m.h -- DEV09 interface Abalone, frente M: the full-screen menus (the X/Y menu and its screens, the save and
// load lists, the shop, the exchange) described as TUI1 records (ct_ui.h, docs/TUI1.md) instead of drawn.
//
// The menu code paints into a 256x224 picture (or the wide menu's) and sometimes into off-screen strips it blits
// later with an offset, and some of its windows are painted over text drawn before them. So the records are collected
// here first, where a later paint can erase them and a strip blit can move them, and are published through ct_ui.h
// right before the picture is presented (CtUiMFlush), with the picture's offset in the presented frame (the 256 menu
// pillarboxed in the widescreen). Code written for this project. Off (CtUiOn() == 0) = every call is a no-op.
#pragma once
#include <stdint.h>

int  CtUiMOn(void);                 // CtUiOn() and a menu picture is being composed (between Begin and End)
void CtUiMBegin(void);              // a menu picture starts: the picture's records are dropped, capture on
void CtUiMEnd(void);                // capture off (the records stay for CtUiMFlush)
// Off-screen strips: records drawn while the target is a bound buffer go to its layer (1..3) and reach the picture
// only through CtUiMLayerBlit, shifted by (dx, dy) and kept when their cell lands inside [x0, x1) x [y0, y1).
void CtUiMLayerBind(int layer, const void* buffer);
void CtUiMTarget(const void* buffer);          // the buffer the next records are drawn into (layer 0 if not bound)
void CtUiMLayerClear(int layer);
void CtUiMLayerBlit(int layer, int dx, int dy, int x0, int y0, int x1, int y1);
// Records. Glyphs of one group (CtUiMBreak closes a group) that touch on one row in one colour become one text; a
// one-cell gap is a space, a wider gap starts another text. Codes 20-2F are the game's icons (2D, the menu's colon,
// is the letter ':').
void CtUiMBreak(void);
void CtUiMPreferir(int cat);   // the game-text category the next glyph runs belong to (-1: none); see CtUiPreferir
void CtUiMGroup(unsigned id);                   // the next glyphs belong to group `id` (a string the caller tracks)
void CtUiMGlyph(int x, int y, int code, int color);
void CtUiMText(int x, int y, int cells, int size, int color, int align, const char* utf8);
void CtUiMTextLiteral(int x, int y, int cells, int size, int color, int align, const char* utf8);   // never translated
void CtUiMPanel(int x, int y, int w, int h, int kind);
void CtUiMCursor(int x, int y, int kind);
void CtUiMGauge(int x, int y, int w, int h, int value, int max, int kind);
void CtUiMIcon(int x, int y, int code);
void CtUiMArte(int x, int y, int w, int h, int kind, int charId, int flags);   // character art (CtUiArte)
// A paint over [x, x+w) x [y, y+h) of the current target: the letters, icons, cursors and gauges under it go, and so
// do the panels wholly inside it.
void CtUiMErase(int x, int y, int w, int h);
int  CtUiMMark(void);                           // the picture's record count, for CtUiMDrop
void CtUiMDrop(int from, int to);               // drop the picture's records [from, to) (a picture drawn again wider)
void CtUiMSave(void);                           // keep the picture's records (the frozen picture of the close fade)
void CtUiMRestore(void);                        // ... and put them back
int  CtUiMCount(void);
// Publish the picture's records through ct_ui.h as a full-screen menu (CT_UI_MENU), moved by (dx, dy).
void CtUiMFlush(int dx, int dy);
// Window detection over a captured BG2 chrome tilemap (32 x 28 words): a panel per 9-slice window (the window
// tiles 0x3DC-0x3EF, the Save buttons 0x300-0x313, the ribbon box 0x3A4-0x3AC), for map rows [rowLo, rowHi],
// columns [colLo, colHi], drawn shifted down by yShift and clipped to lines [clipTop, clipBot). which: bit 0 the
// windows and buttons, bit 1 the ribbon box.
void CtUiMPanelsFromMap(const uint16_t* tm, int tmw, int rowLo, int rowHi, int colLo, int colHi, int yShift,
                        int clipTop, int clipBot, int which);
