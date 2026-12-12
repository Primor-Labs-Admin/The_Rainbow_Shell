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
int CtPlaybackAttach(CtPlayback* p,CtAudio* a);
/* True for an unfinished external PCM effect on a driver-owned pair.
 * Does not count looping music or advance playback. */
int CtPlaybackEffectsBusy(const CtPlayback* p,const uint8_t* ram);
#endif
