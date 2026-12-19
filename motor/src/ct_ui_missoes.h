// ct_ui_missoes.h -- The Rainbow Shell: "Missões" (the adventure diary, TE-15) as a tab of the Y menu's ribbon,
// between Grupo (the ROM's option 4, Exchange) and Salvar (option 5, Save). Abalone and Madrepérola interfaces only.
//
// The ROM's ribbon has six options and its mover (C2/E9E5) wraps 0..5. The diary is not a game screen: it is the
// host's read-only panel (diario_aventura.gd), opened exactly as before (journal-view + pause-kind M). So the new tab
// is a position of the CURSOR only, never a value of the ROM's option ($0411): while the cursor is on Missões the
// ROM's option stays the one it came from (4 coming from Grupo, 5 coming from Salvar), and stepping off it moves the
// ROM's option only when the cursor really changes ROM option (Missões -> Salvar from 4, Missões -> Grupo from 5),
// through the ROM's own mover and its builders. Grupo -> Missões -> Grupo, Salvar -> Missões -> Salvar never touch the
// game's RAM. Off (TRS_UI_MISSOES absent, the classic look, motor outside the Abalone) = the six-option ribbon as ever.
//
// The 7-tab bar (picture order): 0 Equipar, 1 Itens, 2 Técnicas, 3 Ajustes, 4 Grupo, 5 Missões, 6 Salvar.
#ifndef CT_UI_MISSOES_H
#define CT_UI_MISSOES_H

#define CT_MISSOES_TAB 5          // Missões's place on the 7-tab bar
#define CT_MISSOES_N   7          // tabs on the bar with Missões

// One L/R press on the ribbon (dir +1 = right, -1 = left) with the cursor at ROM option `opt` (0..5) and `missoes`
// (1 = on the Missões tab). Writes the new Missões state to *novo and returns the step the ROM's own mover must take:
// 0 = none (the cursor only moved onto or off the Missões tab, the ROM's option already is the visible one), else dir.
static inline int CtMissoesPasso(int opt, int missoes, int dir, int* novo) {
  int d = dir > 0 ? 1 : dir < 0 ? -1 : 0;
  if (novo) *novo = 0;
  if (!d) { if (novo) *novo = missoes ? 1 : 0; return 0; }
  if (!missoes) {
    if ((d > 0 && opt == 4) || (d < 0 && opt == 5)) { if (novo) *novo = 1; return 0; }   // onto Missões
    return d;                                                                            // the original move
  }
  // off Missões: toward the ROM option it came from = no ROM step; toward the other one = the ROM's own 4 <-> 5 step
  if ((d > 0 && opt == 5) || (d < 0 && opt == 4)) return 0;
  return d;
}

// The tab shown on the 7-tab bar for ROM option `opt` and the Missões state.
static inline int CtMissoesIndice(int opt, int missoes) {
  if (missoes) return CT_MISSOES_TAB;
  return opt < 0 ? 0 : opt <= 4 ? opt : 6;
}

// The ROM option a 7-tab bar index stands for (-1 = Missões, no ROM option).
static inline int CtMissoesOpcao(int aba) {
  return aba == CT_MISSOES_TAB ? -1 : aba < CT_MISSOES_TAB ? aba : 5;
}

#endif
