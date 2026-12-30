// ct_ui_b.h -- DEV09 frente B (combate): the battle's windows and letters as TUI1 records for the Abalone host
// (docs/TUI1.md, motor/src/ct_ui.h). Presentation only: the fight's state is read, never written; nothing here
// runs unless TRS_UI_ABALONE is on (CtUiOn), and then the motor draws none of the battle's windows itself.
#pragma once
#include <stdint.h>

// The HUD strip (party, commands, Tech list, item list, enemy names), laid out as Abalone panels. What the panels say is
// read from the strip's image as the fight's NMI last uploaded it (what the cartridge shows this frame: the same moment
// a window opens, a hand moves or a name lights) and the party's numbers from the fight's WRAM.
typedef struct {
  const uint8_t* mem;      // the battle's WRAM bank $7E
  const uint8_t* vram;     // the strip's image as shown this frame (battle.h CT_BSTRIP_VRAM_SIZE bytes)
  int src;                 // the list its rows 1..6 came from (CtBattleStripSrc): 0x0CC0, 0xA6E1 or 0x0E80
  int bandTop, bandLines;  // the strip's band as the HDMA table shows it (bandLines 0 = no strip on screen)
  int y0;                  // the strip's first screen line (160 at the bottom, 8 at the top); the strip is 48 lines
  int spaceW;              // the picture's logical width (256, or the widescreen's)
  int alpha;               // the panels' opacity 0-255
  // The compact menu (CtUiBattleCompact): each combatant's foot in the picture's space ($1D0C / $1D23 + the view's
  // offset in the picture; 0-2 the party, 3-10 the enemies), for the list that opens beside the seat choosing and
  // keeps off the others.
  int footX[11], footY[11];
  int foeX[8], foeY[8];    // the enemies' feet where the picture draws them, for the HP bars (set only when they are on)
  int foeHand;             // the target hand: bit k = it points at enemy k now, bit 8 + k = enemy k is the first target
  int liveX[11], liveY[11], headY[11];   // for the technique names (Rebirth): the feet as drawn, and the top of each figure's
                                         // cells (0 = not drawn this frame)
} CtUiBattleHud;

// The compact battle menu (the producer's choice of 2026-12-13, "Lista ao lado", docs/MENU_BATALHA_COMPACTO.md): the
// party as small cards in the top-right corner, the command / Tech / item list beside the seat choosing, no strip.
// On with TRS_UI_BATALHA=compacto (and the interface Abalone on); anything else = the strip layout as before.
int CtUiBattleCompact(void);
// The compact menu arranged for the Rebirth theme (party bottom right, list bottom left); 0 when the compact menu is off.
int CtUiBattleRebirth(void);
int CtUiBattleFixo(void);                      // 1 = the Time Egg's or the Abalone's arrangement, with places of its own
int CtUiBattleOver(void);                      // 1 = the Abalone's: the Tech / Item list opens over the commands, with its own description
// The compact menu's party cards: their left edge (*x) and the line under them, in the picture's space.
int CtUiBattleCardsBottom(int spaceW, int* x);
// A bar with the HP left under each enemy on the field (TRS_BARRA_INIMIGO; docs/BARRA_INIMIGO.md): 0 off, 1 every
// enemy, 2 every
// enemy, with a "?" for the HP of the ones never beaten.
int CtUiBattleFoeBars(void);
// The Rebirth theme's pile of rewards, on the right: each line the results show joins it and stays. `kind` = the ROM's
// message id (0 experience, 1 tech points, 2 gold, 3 an item, 4 level up, 5-7 a technique learned); -1 forgets the pile.
// 0 = refused (another theme, no words): the window keeps the line.
int CtUiBattleReward(int kind, const char* words);
// On the field, after the fight: the pile stays for what is left of its time, then fades; `talk` (a dialogue box is up) ends it.
void CtUiBattleRewardsField(int spaceW, int talk);
// The Rebirth theme's technique name over whoever uses it: `mask` = the combatants (bit 0-2 the party, 3-10 the enemies).
// 0 = refused (another theme, no words, or too long for a label). mask 0 forgets every name (a fight begins).
int CtUiBattleSkill(int mask, const char* name);
// The same for the party's technique `tech`, chosen by `seat`: over every member taking part.
void CtUiBattlePartySkill(const uint8_t* mem, int seat, int tech);
void CtUiBattleHudPublish(const CtUiBattleHud* in);

// The message window (tech names, target names, descriptions, system messages, the victory's lines): the window's band
// in the original (top line, lines: 24 = open) and the words typed so far (CtBattleUiMsgText).
void CtUiBattleMessage(int top, int lines, int spaceW, int alpha, const char* text);

// A damage / restore number (or a miss) over a combatant: its centre x and top line in the picture's space.
// kind: 0 damage, 1 miss, 2 restore (HP or MP).
void CtUiBattlePopup(int centerX, int y, int kind, int value);
void CtUiBattleCritico(int centerX, int y);   // rótulo "Crítico" acima do número crítico (só o host Rebirth desenha)

// The panels' horizontal frame in the space (shared by the HUD and the message window).
void CtUiBattleFrame(int spaceW, int* x0, int* w);
