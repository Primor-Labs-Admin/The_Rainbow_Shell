/* Native Tech pacing planner. No clocks, environment, files, audio or game writes.
 * The caller must advance the real audio clock once per host tick, including holds.
 * An extra simulation step requires a fresh observation after the first step.
 * The interactive host supplies the clock, step and effect probes. */
#ifndef CT_TECH_PACING_H
#define CT_TECH_PACING_H
#include "battle.h"
#include "ct_mod_selection.h"
/* Session tokens are validated against the installed manifest by Abalone.
 * CLI consumers accept only one explicit selection and a canonical rate. */
static inline int CtTechProfileRate(const char* selection,const char* token) {
  if (!selection || !*selection || !token || strchr(selection,',') ||
      !CtModSelectionValid(selection)) return 100;
  if (!strcmp(token,"150")) return 150;
  if (!strcmp(token,"200")) return 200;
  return 100;
}
typedef struct { int start, attacker, eligible; } CtTechWindow;
typedef struct { unsigned phase, saved; int start, attacker, active, rate; } CtTechPacer;
enum { CT_TECH_NORMAL = 100, CT_TECH_MAX_RATE = 200, CT_TECH_MAX_HOLD = 3600 };
static inline CtTechWindow CtTechObserve(const CtBattleHost* h) {
  CtTechWindow w = {0, -1, 0};
  if (!h || !h->mem) return w;
  w.start = h->actStart; w.attacker = h->actAttacker;
  w.eligible = h->actActive && h->actIsTech && !h->actItemId && !h->actPhysScript &&
      h->actAttacker >= 0 && h->actAttacker < 11 && h->frames >= h->actStart &&
      h->mem[0xA013] && !h->mem[0xCD02] && !(h->mem[0x2A1F]&0x40) &&
      h->ascOn && h->ascLoaded && (h->actEndByScript || h->actScriptEnd) &&
      !h->actStatusFx && !h->actForced && !h->actDropTech &&
      !h->bootPostPending && !h->sndStall && !h->ascStall &&
      !h->actEndRel && !h->actEndHold && !h->victoryHold && !h->defeatT &&
      !h->fleeTriggered && !h->fleeStage && !h->resetReq && !h->endReason;
  return w;
}
static inline void CtTechReset(CtTechPacer* p) { *p = (CtTechPacer){0}; }
static inline int CtTechSame(const CtTechPacer* p, CtTechWindow w) {
  return p->active && w.eligible && p->start == w.start && p->attacker == w.attacker;
}
/* Returns the upper bound on logic steps in this host tick. Rate is explicit
 * percent, 100..200; absent/invalid or blocked windows use exactly one step.
 * Credit is accumulated only for extra steps actually committed. */
static inline int CtTechBudget(CtTechPacer* p, CtTechWindow w, int rate) {
  if (!w.eligible || rate <= CT_TECH_NORMAL || rate > CT_TECH_MAX_RATE) {
    CtTechReset(p); return 1;
  }
  if (!CtTechSame(p,w) || p->rate != rate) {
    CtTechReset(p); p->active=1; p->start=w.start; p->attacker=w.attacker; p->rate=rate;
  }
  p->phase += (unsigned)(rate - CT_TECH_NORMAL);
  if (p->phase < 100) return 1;
  p->phase -= 100;
  return 2;
}
static inline int CtTechCanExtra(const CtTechPacer* p, CtTechWindow before, CtTechWindow after, int budget) {
  return budget == 2 && CtTechSame(p,before) && CtTechSame(p,after);
}
static inline void CtTechCommitExtra(CtTechPacer* p) {
  if (p->active && p->saved < CT_TECH_MAX_HOLD) ++p->saved;
}
/* Optional audio-tail hold, only at an explicitly identified pre-close
 * boundary and for the same action. The host must measure effect activity,
 * not music, and must never use this to hold a loader or a different action. */
static inline int CtTechHold(CtTechPacer* p, int start, int attacker, int preclose, int effect_busy) {
  if (!p->active || p->start != start || p->attacker != attacker || !preclose ||
      effect_busy <= 0 || !p->saved) return 0;
  --p->saved; return 1;
}
/* Gate is scoped to a single outer tick, never serialized. Multiple EndTech
 * tracks in one logic pass must not debit more than one wall tick. On the
 * extra pass defer the close to the next wall tick without debiting credit. */
typedef struct { CtTechPacer* pacer; int extra, held; } CtTechEndGate;
static inline int CtTechEndGateHold(CtTechEndGate* g,CtTechWindow w,int effect_busy) {
  if (!g || !g->pacer || !CtTechSame(g->pacer,w)) return 0;
  if (g->held) return 1;
  if (effect_busy <= 0) return 0;
  if (g->extra || CtTechHold(g->pacer,w.start,w.attacker,1,effect_busy)) {
    g->held=1; return 1;
  }
  return 0;
}
#endif
