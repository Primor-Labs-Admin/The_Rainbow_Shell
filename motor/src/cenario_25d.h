// cenario_25d.h -- a mod (HD-World, a test): a room of cenario_hd.h drawn from separate pieces (floor, walls, furniture)
// standing in depth, with the frame's characters upright at their feet. Picture only: the game never sees it.
//
// CT_CENARIO_25D=1 (or "DISTANCE,TURN": the camera's distance in map pixels, and the most it turns, in degrees), with
// in cenario.txt:   relevo ART.png PIECES.txt      the areas that use that art. PIECES.txt:
//     atlas NAME.png
//     quadro X D H U V  (four times)               a flat piece: map pixels from the area's corner (D: depth on the
//                                                  floor, H: height over it) and the atlas pixel there;
//                                                  a last number is its light (1: the art's own colours)
//     apoio X0 D0 X1 D1 H0 H1                      a place a character stands or lies on: H0 over the floor at X0, H1 at
//                                                  X1 (a bed: the same; a stair going down: below 0). The first that fits holds
//     coberta X0 D0 X1 D1 H0 H1 N                  an apoio with a blanket: the figure's lines less than N over its feet are under it
//                                                  (Crono asleep: only the hair shows)
//     deitado                                      the pieces from here on only while someone lies under a `coberta`; `sempre` ends it
//     rampa X0 D0 X1 D1 H0 H1                      the same along the depth: H0 at D0, H1 at D1 (a stair climbed away from us)
//     pendura OBJECT D                             the scene's object number OBJECT hangs at depth D (a bell in its arch), not on
//                                                  the floor under it
//     saida X D                                    a way out at the room's near edge, before which an arrow lies on the floor (X: its
//                                                  middle, D: the floor's edge there); CT_SAIDAS=0 leaves them out
//     quando X Y ART.png                           the pieces from here on only while the frame shows ART.png at the area's
//                                                  pixel X,Y (a flag's or the water's other pictures); `sempre` ends it
//     luzvol ART X0 D0 STEP HSTEP N DX DD K        the window's sun in the air of the room: ART holds N floors of the area, one under
//                                                  the other, STEP map pixels per texel, HSTEP between floors; red = the sun
//                                                  passes there, green = the room's brightness. It lights the characters where they
//                                                  stand and lays their shade DX,DD per pixel of height; K: the room's own level
//     imagem DEPTH.png K CX CY X D DIST TOP        the room already drawn (motor/tools/sala_imagem.c), instead of `quadro`: the atlas is
//                                                  the picture itself, K points a map pixel, seen by a still camera over (X, D), whose
//                                                  centre falls on its point CX,CY; DEPTH: how near each point is (1/distance * 65535 /
//                                                  TOP), 16 bits in red and green, as the change of the step along the line, + 32768.
//                                                  The room then slides whole; only for a `semluz` room
//     recortes ART.png DEPTH.png                   the sheet of a drawn room's parts that come and go, and how near their points are (the same TOP)
//     recorte X Y W H SX SY                        under a `quando` or `deitado`: the part at SX,SY of that sheet, W x H, goes at X,Y of the picture
//                                                  wherever it is nearer than what is there
//     semluz                                       the art already carries the map's shadows: the game's math is not laid again
// A point (X,D,H) is where the game's flat picture shows (X, D-H): seen from the front and from afar the two agree.
// Without the variable the lines are skipped and the room is drawn flat.
#ifndef CT_CENARIO_25D_H
#define CT_CENARIO_25D_H
#include "motion.h"
#include "sprite_hd.h"
int CtCen25On(void);
int CtCen25Dark(int set);                                 // 1 = `semluz`: the light below is not used
int CtCen25Load(const char* path, const char* dir);       // the pieces' number, from 1; 0 = refused
int CtCen25Ready(int set);                                // asks for it too; 0 = not here (yet): draw the room flat meanwhile
void CtCen25Want(int set);                                // the game is on its way to that room: bring its pieces
// The frame: `out` holds the flat picture (RGB, w*k x 224*k); what is not the room (text box, captions) stays. camX/camY:
// the map place of the picture's corner; sx/sy: each owner's shift in 1/k pixels; hdo/hdOf: the objects with HD art.
// light: what the game's own colour math adds at each area pixel of the flat picture (RGB, lw x lh), or NULL.
int CtCen25Draw(int set, int areaX, int areaY, int areaW, const CtMotFrame* cur, double camX, double camY, const int* sx, const int* sy,
                const CtSprHdObj* hdo, int nhd, const uint8_t* hdOf, const int16_t* light, int lw, int lh, int w, int k, uint8_t* out);
// What a fight does to the room's picture, under the characters, for the next CtCen25Draw only: every channel v becomes
// v * mul / 256 + add (a critical hit's flash), then plus dif at each game pixel of the picture (an effect; NULL: none).
typedef struct { int mul[3], add[3]; const int16_t* dif; } CtCen25Tone;
void CtCen25Over(const CtCen25Tone* t);
// The gate open in the room, for the next CtCen25Draw only: the disc where the game takes the map off the screen (centre and
// radius in the picture's pixels) and what shows there (RGB, 1x, `stride` pixels a row). It stands in the room's depth with
// the object drawn in it, over the room; the characters that meet it are drawn over it.
void CtCen25Gate(double cx, double cy, double r, const uint8_t* rgb, int stride);
#endif
