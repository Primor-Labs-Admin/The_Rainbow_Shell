/* The Rainbow Shell (orquestra): the shadow mix's recorded voices (mixer.h CtMixerSombra.voz). Synthetic data only.
   The chip's output and sound RAM stay what ct_mixer_render gives; a voice the hook takes sounds from it in the shadow
   only; a hook that takes nothing leaves the shadow equal to the chip; the key-on reaches the hook once, with the
   directory's start address; a recorded voice may run past 16 bits (clamped only in the sums). */
#include "../src/sound/mixer.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ramA[65536], ramB[65536];
static CtMixerSombra shadow;
static CtMixer a, b;
static int16_t orig[4096], primary[4096], alt[4096];
static int keyons, lastAdr, mode, calls;
static int hook(void* ctx, int ch, const uint8_t* aram, int keyon, uint16_t adr, int pitchReg, int pitch, int* raw) {
  (void)ctx; (void)aram; (void)pitchReg; (void)pitch;
  calls++;
  if (keyon) { keyons++; lastAdr = adr; }
  if (mode == 0 || ch != 0) return 0;                  // takes nothing / only voice 0
  *raw = mode == 2 ? 100000 : ((calls & 16) ? 12000 : -12000);
  return 1;
}
static void setup(CtMixer* m, uint8_t* ram) {
  ct_mixer_init(m, ram);
  ct_mixer_directory(m, 0x02);                         // DIR $0200: entry 0 = start $0300, loop $0300
  ram[0x200] = 0x00; ram[0x201] = 0x03; ram[0x202] = 0x00; ram[0x203] = 0x03;
  ram[0x300] = 0xB3;                                   // shift 11, filter 0, loop + end
  for (int i = 1; i < 9; i++) ram[0x300 + i] = (uint8_t)(i & 1 ? 0x7F : 0x91);
  ct_mixer_flags(m, 0x20);                             // echo writes off, no mute, no reset
  ct_mixer_main_volume(m, 100, 100);
  ct_mixer_voice_volume(m, 0, 100, 100);
  ct_mixer_voice_volume(m, 1, 60, 60);
  ct_mixer_voice_key_on(m, 0, 0, 0x1000, 0x8F, 0xE0, 0);
  ct_mixer_voice_key_on(m, 1, 0, 0x0800, 0x8F, 0xE0, 0);
  ct_mixer_key_on(m, 0x03);
}
static void run(int md) {
  memset(ramA, 0, sizeof ramA); memset(ramB, 0, sizeof ramB); memset(&shadow, 0, sizeof shadow);
  setup(&a, ramA); setup(&b, ramB);
  shadow.keepAdr = 0x86; shadow.keepAnd = 255; shadow.voz = hook; mode = md; keyons = 0; lastAdr = -1; calls = 0;
  ct_mixer_render(&a, orig, 2048);
  ct_mixer_render_sombra(&b, primary, alt, &shadow, 2048);
  assert(!memcmp(orig, primary, sizeof orig));         // the chip's output: unchanged
  assert(!memcmp(ramA, ramB, sizeof ramA));            // and its sound RAM
  assert(keyons == 2 && lastAdr == 0x0300);            // one key-on per voice, the start address
  assert(calls == 8 * 2048);                           // every voice (the idle ones too), every sample
}
int main(void) {
  run(0);
  assert(!memcmp(alt, orig, sizeof alt));              // a hook that takes nothing: the shadow is the chip
  long nz = 0; for (int i = 0; i < 4096; i++) nz += orig[i] != 0;
  assert(nz > 1000);                                   // (the chip does sound)
  run(1);
  long dif = 0; for (int i = 0; i < 4096; i++) dif += alt[i] != orig[i];
  assert(dif > 1000);                                  // voice 0 from the hook
  run(2);                                              // raw 100000: hotter than 16 bits, clamped in the sum only
  int top = 0; for (int i = 0; i < 4096; i++) if (alt[i] > top) top = alt[i];
  assert(top == (32767 * 100) >> 7);                  // the sum clamped at 16 bits, then the main volume (100/128);
                                                       // a voice clamped at 16 bits before its volume would give 19989
  printf("ct_audio_orquestra_test: OK (chip unchanged; hook-off shadow = chip; voice 0 recorded: %ld samples differ)\n", dif);
  return 0;
}
