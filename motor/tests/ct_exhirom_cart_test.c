#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "snes.h"
#include "cart.h"

void snes_reset(Snes* snes, bool hard) {
  (void)snes;
  (void)hard;
}

static void set_header(uint8_t* rom, size_t off, uint8_t map_mode, uint16_t reset) {
  memset(rom + off, 0, 0x40);
  memcpy(rom + off, "SYNTHETIC CHRONO", 16);
  rom[off + 0x15] = map_mode;
  rom[off + 0x16] = 0x00;
  rom[off + 0x17] = 0x0D;
  rom[off + 0x18] = 0x00;
  rom[off + 0x19] = 0x01;
  rom[off + 0x1C] = 0xFF;
  rom[off + 0x1D] = 0xFF;
  rom[off + 0x1E] = 0x00;
  rom[off + 0x1F] = 0x00;
  rom[off + 0x3C] = (uint8_t)(reset & 0xFF);
  rom[off + 0x3D] = (uint8_t)(reset >> 8);
}

int main(void) {
  const int size = 0x800000;
  uint8_t* rom = (uint8_t*)calloc((size_t)size, 1);
  assert(rom != NULL);

  set_header(rom, 0xFFC0, 0x21, 0x8000);
  rom[0x8000] = 0x78;
  rom[0x050000] = 0x11;
  rom[0x450000] = 0x45;
  rom[0x458000] = 0x58;
  rom[0x460000] = 0x46;

  // Without the second header, the loader sees HiROM and bank $45 aliases $05.
  Snes hi_snes = {0};
  Cart hi_cart = {0};
  hi_snes.cart = &hi_cart;
  hi_cart.snes = &hi_snes;
  assert(snes_loadRom(&hi_snes, rom, size));
  assert(hi_cart.type == 2);
  assert(cart_read(&hi_cart, 0x45, 0x0000) == 0x11);
  free(hi_cart.rom);

  // Install the same bridge written by ctmodapply: duplicate header, ExHiROM mode,
  // reset vector $00:FF00, then SEI; JML $C0:$8000 in the reserved trampoline.
  memcpy(rom + 0x40FFC0, rom + 0xFFC0, 0x40);
  rom[0x40FFD5] = 0x35;
  rom[0x40FFFC] = 0x00;
  rom[0x40FFFD] = 0xFF;
  rom[0x40FF00] = 0x78;
  rom[0x40FF01] = 0x5C;
  rom[0x40FF02] = 0x00;
  rom[0x40FF03] = 0x80;
  rom[0x40FF04] = 0xC0;

  Snes ex_snes = {0};
  Cart ex_cart = {0};
  ex_snes.cart = &ex_cart;
  ex_cart.snes = &ex_snes;
  assert(snes_loadRom(&ex_snes, rom, size));
  assert(ex_cart.type == 3);
  assert(cart_read(&ex_cart, 0x45, 0x0000) == 0x45);
  assert(cart_read(&ex_cart, 0x46, 0x0000) == 0x46);
  assert(cart_read(&ex_cart, 0x45, 0x8000) == 0x58);
  assert(cart_read(&ex_cart, 0xC5, 0x0000) == 0x11);
  assert(cart_read(&ex_cart, 0x00, 0xFF00) == 0x78);

  free(ex_cart.rom);
  free(rom);
  return 0;
}
