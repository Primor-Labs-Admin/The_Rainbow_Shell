// menu_wide.h -- The Rainbow Shell, the "menus_amplos" mod: the X-button menu redrawn across the whole widescreen
// picture (16:9 and wider), from a layout a mod ships (docs/MENUS_AMPLOS.md).
//
// Only the PICTURE changes. The menu's machine (menu.c and field.c: cursor, lists, effects, RAM, saves) runs exactly
// as without the mod; this module reads the same state and draws it in another layout. Without the mod (no layout),
// or with the picture at 256 columns, nothing here runs and the menu is the original one.
//
// The layout is a folder:  menus.txt (positions, colours, labels), fonte.png (8x8 font, 16 x 16 cells by Latin-1
// code, index 0 = transparent), icones/opcao0..5.png (16x16, index 0 = transparent). All of it is the mod's own art.
// The folder must be supplied explicitly by the trusted host. No environment discovery.
#ifndef CT_MENU_WIDE_H
#define CT_MENU_WIDE_H
#include <stdint.h>
#include "menu.h"

typedef struct CtMenuWideState {
  int screen;    // 0 = the ribbon's main screen, 2 = Item
  int opt;       // the ribbon option shown (0..5)
  int selChar;   // the Equip/Status preview's member (charId), -1 = the lead
  int cell;      // Item: list row 0..9, 0x0A/0x0B the two labels, 0x0C+k target member k; -1 = no cursor
  int scroll;    // Item: the list's top slot ($0416)
  int picked;    // Item: the Move-lifted slot, -1 = none
  int pickBlink; // Item: the lifted slot's marker phase (1 = shown)
  int target;    // Item: the target select is up
  int descId, descN;   // Item: the description line (item, characters typed so far)
  const char* era;     // 1.1.5: the era's name for the Y menu's header (NULL = none)
} CtMenuWideState;

void CtMenuWideSetDir(const char* dir);   // the mod bridge: the layout folder of an applied mod
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
int CtMenuWideResourceDigest(uint8_t out[32]);
#endif
void CtMenuWideUseBuiltin(int on);       // 1.1.5: use the layout built into the engine when no mod folder is set (call before the first use)
int  CtMenuWideReady(void);               // 1 = a layout was read (lazily, on the first call)
// The picture width the wide menu draws at for a host picture `hostW` wide: hostW when wider than 256 and a layout is
// ready and valid at that width; else 0 = original menu.
int  CtMenuWideWidth(int hostW);
// Draws state `s` into fb (W x 224 RGB). Returns 1 when drawn, 0 = this screen is not part of the layout (the caller
// shows the original picture).
int  CtMenuWideRender(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s);

#endif
