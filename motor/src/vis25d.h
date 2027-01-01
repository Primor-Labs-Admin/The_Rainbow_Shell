// Generic field-depth renderer recovered from PR 55, without mod presets.
#ifndef CT_VIS25D_H
#define CT_VIS25D_H
#include <stdint.h>
#include "motion.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct Ct25dParams {
  double inclinacao;   // 0..0.4: quanto o pé da tela aproxima (zoom horizontal no pé; 0 = sem perspectiva)
  double escorco;      // 0..0.4: compressão vertical do alto (a distância "encolhe")
  double desfoque;     // 0..4: raio máximo do desfoque, em pixels do quadro original
  double foco;         // 0..1: a linha da tela que fica nítida (fração da altura)
  double faixa;        // 0..0.5: meia-altura da faixa nítida (fração)
  double sombra;       // 0..1: força da sombra no pé dos sprites
  double nevoa;        // 0..1: névoa de distância no alto
  int nevoaR, nevoaG, nevoaB;
  double luzAmbiente; // optional external 0..1 ambient color grade; legacy profiles remain neutral
  double bloom;        // optional map-only highlight diffusion, 0..1
  double sceneLight;   // optional stable per-scene palette adaptation
  double localLight;   // optional halo from isolated bright map pixels, 0..1
  double vinheta;      // 0..1
} Ct25dParams;

// Validate an explicitly selected external profile; empty restores original.
int Ct25dSelect(const char* selected,const char* profile);
// Is an external depth profile active? p receives the validated parameters.
int Ct25dOn(Ct25dParams* p);
// Redesenha o quadro `fb` (RGB w x 224, já com o brilho) com o efeito, na escala k (1..8), em `out` (RGB wk x 224k).
// `m` é o quadro de donos (m->valid e m->w == w). Devolve 0 sem fazer nada se o quadro não serve (sem donos).
int Ct25dRender(const CtMotFrame* m, const uint8_t* fb, int w, int k, uint8_t* out);
// Optional row-parallel execution (R06). The renderer hands out work as fn(ctx, row0, row1); a host that sets `run`
// must call fn over disjoint ranges that cover [0, rows) exactly once and return only when all have finished.
// NULL (the default, and the tests'): every range on the calling thread. The picture is the same either way.
typedef void (*Ct25dRows)(void* ctx, int row0, int row1);
typedef void (*Ct25dParallel)(Ct25dRows fn, void* ctx, int rows);
void Ct25dSetParallel(Ct25dParallel run);
void Ct25dRun(Ct25dRows fn, void* ctx, int rows);          // over [0, rows), on that pool when there is one (cenario_25d.c)

#ifdef __cplusplus
}
#endif
#endif
