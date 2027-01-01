// viagem_3d.h -- Dobra Viva: the time gate and the journey through time, modelled in Blender (a mod's art; hd rooms only).
// salas/portal_3d.png: 128 frames of 320 x 320, 16 a row; R the energy, G its white heat, B the cover (the disc is 128 pixels of radius,
// a halo round it). salas/viagem_3d_1.png to _4: 32 frames each of 1044 x 448, 4 a row, a loop of a flight inside a tube of energy; R the
// bolts, G the walls, B the sparks. The colours are the game's own at that moment: the program of bank $FD goes on running and
// its brightness, its circle and its colours paint the light. Without the files, or before they are read, the older picture stands.
#ifndef CT_VIAGEM_3D_H
#define CT_VIAGEM_3D_H
#include <stdint.h>
#include "seq_gwarp.h"
void CtViagemLoad(const char* dir);       // reads the gate in the background
void CtViagemWant(void);                  // a journey is near: reads its frames in the background
void CtViagemRest(void);                  // a frame without one: lets them go after a while
// The gate's picture (RGBA, 320 x 320) from the colours of the game's own disc (n RGB triples, any order); NULL = no art.
const uint8_t* CtViagemGate(const uint8_t* rgb, int n);
// What the program of the journey asks for in this frame (CtGwarpGet).
extern CtGwarpLook g_viagem;
// The colour of the program's own rays in its picture (256 x 224 RGB): the bolts take it.
void CtViagemTint(const uint8_t* pic);
// The journey's frame for a picture of w game columns, at 4x (w*4 x 896 RGB). 0 = no art.
int CtViagemDraw(int w, uint8_t* out);
const uint8_t* CtViagemOrb(long tick);                       // the closed gate (sprite 158): 128 x 128 RGBA, or NULL without its art
#endif
