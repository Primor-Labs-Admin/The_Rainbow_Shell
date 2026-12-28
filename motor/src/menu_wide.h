// menu_wide.h -- The Rainbow Shell, the "menus_amplos" mod: the X-button menu redrawn across the whole widescreen
// picture (16:9 and wider), from a layout a mod ships (docs/MENUS_AMPLOS.md).
//
// Only the PICTURE changes. The menu's machine (menu.c and field.c: cursor, lists, effects, RAM, saves) runs exactly
// as without the mod; this module reads the same state and draws it in another layout. Without the mod (no layout),
// or with the picture at 256 columns, nothing here runs and the menu is the original one. The Rebirth theme is the exception:
// its pages need no mod and, at 256 columns, are drawn as a 4:3 picture of their own (298 x 224, square pixels).
//
// The layout is a folder:  menus.txt (positions, colours, labels), fonte.png (8x8 font, 16 x 16 cells by Latin-1
// code, index 0 = transparent), icones/opcao0..5.png (16x16, index 0 = transparent). All of it is the mod's own art.
// The folder must be supplied explicitly by the trusted host. No environment discovery.
#ifndef CT_MENU_WIDE_H
#define CT_MENU_WIDE_H
#include <stdint.h>
#include "menu.h"

// The new game's two screens: the battle mode (9) and the name (10).
typedef struct CtMenuWideNome {
  int row;                      // 9: 0 = active, 1 = wait
  const char *active, *wait, *prompt;   // the cartridge's own words, for when there is no translation
  int charId;                   // 10: 0..6 = the party, 7 = the Epoch
  const uint8_t* portrait;      // its picture ([w][h] + RGB), NULL = none
  const uint8_t *codes, *grid;  // the five letters so far, the 8 x 10 keyboard (the game's codes)
  int pos, gridRow, gridCol, msg;   // the letter edited, the key pointed at, 1 = the opening instruction is up
} CtMenuWideNome;
typedef struct CtMenuWideState {
  int screen;    // 0 = the ribbon's main screen, 2 = Item; in the Rebirth layout also 1 = Equip, 3 = Tech,
                 // 5 = the party (Form, and the exchange with the reserve), 6 = Save, 7 = the load list,
                 // 8 = the shop, 4 = the settings (cell = the machine's own, sub 2 = the button editor)
  int opt;       // the ribbon option shown (0..5)
  int selChar;   // the Equip/Status preview's member (charId), -1 = the lead
  int cell;      // Item: list row 0..9, 0x0A/0x0B the two labels, 0x0C+k target member k; -1 = no cursor
  int scroll;    // Item: the list's top slot ($0416)
  int picked;    // Item: the Move-lifted slot, -1 = none
  int pickBlink; // Item: the lifted slot's marker phase (1 = shown)
  int target;    // Item: the target select is up
  int descId, descN;   // Item: the description line (item, characters typed so far)
  const char* era;     // 1.1.5: the era's name for the Y menu's header (NULL = none)
  // The Rebirth layout only, while a target is chosen: what the original overlay shows of the use.
  const uint16_t (*shown)[2];   // HP / MP per party slot as last drawn, NULL = the sheets' own
  const int (*popAmt)[2];       // HP / MP recovered per party slot (-1 = none), NULL = no number up
  int popPool;                  // 1 = the HP number, 2 = the MP one
  int all;                      // the item is for the whole party
  // Equip and Tech (the Rebirth layout only). cell / scroll = the row pointed at and the first row shown of the list.
  int sub;                      // 0 = choosing the member, 1 = the gear slots / the tech list, 2 = the pieces / the target
  int memRow, memScroll;        // the member's row in the three-row window, and the window's first member
  int slot;                     // Equip: the gear slot 0..3 (weapon, helmet, armour, accessory); Tech: the target's party slot
  const uint8_t *cand, *cnt; int n;   // Equip: the pieces that fit the slot, how many of each, the count
  int tab;                      // Tech: 0 single, 1 dual, 2 triple
  // The party: cell / picked = roster slots ($2980 + n), sub = 1 with the reserve. Save and the load list: cell = the slot
  // pointed at (3 = New Game).
  const CtMenuShop* shop;       // the shop, whose equip sub-mode shows the Equip page (NULL = the X menu's)
  const CtMenuWideNome* name;   // screens 9 and 10
  int prompt;                   // Save: the overwrite question, 3 = on Yes, 4 = on No, 0 = not up
  const uint8_t* savePage[3];   // Save and load, the Abalone's grid: the other pages' battery images (NULL = unreadable)
  const char (*saveDates)[17];  // and the nine dates, "" = none; NULL = not given
} CtMenuWideState;

void CtMenuWideSetDir(const char* dir);   // the mod bridge: the layout folder of an applied mod
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
int CtMenuWideResourceDigest(uint8_t out[32]);
#endif
void CtMenuWideUseBuiltin(int on);       // 1.1.5: use the layout built into the engine when no mod folder is set (call before the first use)
int  CtMenuWideReady(void);               // 1 = a layout was read (lazily, on the first call)
// The picture width the wide menu draws at for a host picture `hostW` wide: hostW when wider than 256 and a layout is
// ready and valid at that width; else 0 = original menu. With the Rebirth theme: hostW, or 298 when it is 256.
int  CtMenuWideWidth(int hostW);
// The Rebirth pages fill the host's window: `w` widened to the window's shape (CtTeUiJanela), never narrowed, WMAXW at
// most. Any other theme, or a host that does not say: `w`.
int  CtMenuWideFill(int w);
// 1 = that wide menu is laid out for the Rebirth theme: the ribbon's options go down the side, so Up / Down walk them too.
int  CtMenuWideRebirth(int hostW);
// Draws state `s` into fb (W x 224 RGB). Returns 1 when drawn, 0 = this screen is not part of the layout (the caller
// shows the original picture).
int  CtMenuWideRender(const CtMenuHost* h, uint8_t* fb, int W, const CtMenuWideState* s);

#endif
