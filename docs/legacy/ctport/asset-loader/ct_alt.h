/* ct_alt: carregador genérico de recursos gráficos alternativos (formato CTALT1, do Rainbow Shell Asset Studio).
 * Só apresentação: nada de lógica, colisão ou posição. Sem chamador no laço de desenho do jogo.
 * O hospedeiro passa apenas as pastas dos mods LIGADOS. Qualquer dúvida = NULL = arte original. */
#ifndef CT_ALT_H
#define CT_ALT_H
#include <stdint.h>
#include <stddef.h>

typedef struct CtAltSet CtAltSet;
typedef struct {
  int scale, lw, lh, ax, ay;   /* escala 2/4/8; tamanho e âncora LÓGICOS */
  int w, h;                    /* pixels alternativos = lógico * escala */
  const uint8_t* idx;          /* w*h índices; 0 = transparente */
  const uint8_t* pal;          /* 256 cores RGB */
} CtAltArt;

/* dirs[i] contém alt/indice.txt. Mods sem índice são ignorados; entradas inválidas são recusadas e contadas. */
CtAltSet* CtAltOpen(const char* const* dirs, int ndirs);
void CtAltClose(CtAltSet* set);
/* escala 1 = original = NULL. NULL também se ausente, inválida ou disputada por dois mods. */
const CtAltArt* CtAltFind(const CtAltSet* set, const char* id, int scale);
int CtAltLoaded(const CtAltSet* set);
int CtAltRefused(const CtAltSet* set);
int CtAltConflicts(const CtAltSet* set);
/* Desenha no canto lógico (x,y) de uma tela RGB ampliada `out` vezes. O tamanho na tela é SEMPRE lógico*out,
 * qualquer que seja a escala da arte. Recorta nas bordas. Devolve quantos pixels escreveu. */
size_t CtAltDraw(uint8_t* rgb, int width, int height, int out, int x, int y,
                 const CtAltArt* art, int flipH, int flipV);
#endif
