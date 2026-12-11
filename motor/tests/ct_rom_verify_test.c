#include <assert.h>
#include <stdlib.h>
#include "rom_verify.h"

int main(void) {
  uint8_t* image = (uint8_t*)calloc((size_t)CT_ROM_EXPANDED_SIZE, 1);
  char sha[41];
  long len;
  assert(image != NULL);

  unsetenv("CT_ROM_PONTE_SHA1");
  len = CT_ROM_EXPANDED_SIZE;
  assert(CtRomVerify(image, &len, "synthetic 8 MiB") == NULL);

  CtSha1Hex(image, CT_ROM_EXPANDED_SIZE, sha);
  assert(setenv("CT_ROM_PONTE_SHA1", sha, 1) == 0);
  len = CT_ROM_EXPANDED_SIZE;
  assert(CtRomVerify(image, &len, "synthetic 8 MiB") == image);

  assert(setenv("CT_ROM_PONTE_SHA1", "0000000000000000000000000000000000000000", 1) == 0);
  len = CT_ROM_EXPANDED_SIZE;
  assert(CtRomVerify(image, &len, "synthetic 8 MiB wrong hash") == NULL);

  CtSha1Hex(image, CT_ROM_SIZE, sha);
  assert(setenv("CT_ROM_PONTE_SHA1", sha, 1) == 0);
  len = CT_ROM_SIZE;
  assert(CtRomVerify(image, &len, "synthetic 4 MiB bridge") == image);

  unsetenv("CT_ROM_PONTE_SHA1");
  free(image);
  return 0;
}
