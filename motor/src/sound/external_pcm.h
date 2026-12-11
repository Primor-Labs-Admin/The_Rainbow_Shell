#ifndef CT_EXTERNAL_PCM_H
#define CT_EXTERNAL_PCM_H
#include <stddef.h>
#include <stdint.h>
typedef struct CtExternalPcm { int16_t* samples; size_t frames; } CtExternalPcm;
/* Decode strict little-endian PCM16 WAV in memory; stereo output at 32040Hz.
   On failure, returns 0 and leaves out empty. Caller frees via CtExternalPcmFree.
   out must be empty on entry. No file discovery, state writes or audio assets. */
int CtExternalPcmWav(const uint8_t* src,size_t bytes,CtExternalPcm* out);
void CtExternalPcmFree(CtExternalPcm* out);
#endif
