#ifndef CT_EXTERNAL_PLAYBACK_H
#define CT_EXTERNAL_PLAYBACK_H
#include "../audio.h"
typedef struct CtPlayback CtPlayback;
CtPlayback* CtPlaybackLoad(const char* root,const char* selected);
void CtPlaybackFree(CtPlayback* p);
#if !defined(_WIN32) || defined(CT_WIN_POSIX)
/* Effective decoded content only; NULL represents no accepted profile. */
int CtPlaybackEffectiveDigest(const CtPlayback* p,uint8_t out[32]);
#endif
/* The Rainbow Shell: whole songs from the instrument mod's folder (trilha.h). Adds them to *p (created when NULL).
 * Returns 1 when the selected mod is of this kind, 0 when it is another kind or invalid. */
int CtPlaybackTrilha(CtPlayback** p,const char* root,const char* selected);
/* The Rainbow Shell, "Aprimoramento de FX": the package's effects switched during play (the launcher's Som page, with the game paused). Off: the chip's own.
 * set: 1 on, 0 off, -1 only asks, -2 no such package here. Returns 1 / 0, or -1 when there is none to switch. */
int CtPlaybackFx(int set);
/* Adds the effects of `selected` to *p (created when NULL), for a session that started without them. 1 = they are there. */
int CtPlaybackEfeitos(CtPlayback** p,const char* root,const char* selected);
int CtPlaybackAttach(CtPlayback* p,CtAudio* a);
/* True for an unfinished external PCM effect on a driver-owned pair.
 * Does not count looping music or advance playback. */
int CtPlaybackEffectsBusy(const CtPlayback* p,const uint8_t* ram);
#endif
