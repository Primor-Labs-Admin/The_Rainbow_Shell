#ifndef CT_TE_CONTROL_POLICY_H
#define CT_TE_CONTROL_POLICY_H
#include <stdint.h>
/* The Rainbow Shell's action layer. Serial/raw SNES button bits are deliberately not
 * rewritten: scripts and sequence stages continue receiving the original
 * button word, including simultaneous L/R/A. Only normal action consumers use
 * these helpers. The classic/non-embedded paths retain their original input. */
#define CT_TE_RAW_B     0x001u
#define CT_TE_RAW_Y     0x002u
#define CT_TE_RAW_SEL   0x004u
#define CT_TE_RAW_START 0x008u
#define CT_TE_RAW_A     0x100u
#define CT_TE_RAW_X     0x200u
#define CT_TE_RAW_L     0x400u
#define CT_TE_RAW_R     0x800u
#define CT_TE_RAW_FACE_SHOULDERS (CT_TE_RAW_A|CT_TE_RAW_B|CT_TE_RAW_X|CT_TE_RAW_Y|CT_TE_RAW_L|CT_TE_RAW_R|CT_TE_RAW_SEL|CT_TE_RAW_START)
static inline int CtTeMenuHeld(uint16_t serial,int modern) {
    return modern ? (serial & CT_TE_RAW_FACE_SHOULDERS)==CT_TE_RAW_Y : !!(serial & CT_TE_RAW_X);
}
static inline int CtTeDashHeld(uint16_t serial,uint8_t decoded,int modern) {
    return modern ? !!(serial & CT_TE_RAW_X) : !!(decoded & 2);
}
/* The decoded legacy world consumer sees Menu in bit 6 and Formation in
 * bit 0. Preserve all other actions, including L/R and vehicle controls.
 * Formation (the exchange with the reserve) is L alone here, see below:
 * the RPG menu's own page only reorders the three. Never write this
 * projection back into the shared script-visible WRAM. */
static inline uint16_t CtTeWorldActions(uint16_t decoded,uint8_t raw,int modern) {
    if(!modern)return decoded;
    return (uint16_t)((decoded & ~0x0041u) | ((raw & 0xfFu)==0x04u?0x0040u:0));
}
/* The exchange with the reserve: the game's Y is the menu here, so it is L,
 * alone. The game's own gates (story, scene, dialogue) still apply. */
static inline int CtTeExchangeHeld(uint16_t serial,int modern) {
    return modern ? (serial & CT_TE_RAW_FACE_SHOULDERS)==CT_TE_RAW_L : !!(serial & CT_TE_RAW_Y);
}
/* Only a fresh solitary Start in a recognized ordinary gameplay context
 * requests a modal. In a script-controlled context Start remains raw input. */
static inline int CtTePauseRequest(uint16_t held,uint16_t edges,int ordinary) {
    return ordinary && (edges & CT_TE_RAW_START) && (held & CT_TE_RAW_FACE_SHOULDERS)==CT_TE_RAW_START;
}
#endif
