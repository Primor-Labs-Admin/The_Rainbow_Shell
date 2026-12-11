#include "../src/ct_dialogue_addr.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
  assert(CtDialogueAssetId(0xC00000)==0);
  assert(CtDialogueAssetId(0xFFFFFF)==0x3FFFFF);
  assert(CtDialogueAssetId(0x400000)==0x400000);
  assert(CtDialogueAssetId(0x442000)==0x442000);
  assert(CtDialogueAssetId(0x7DFFFF)==0x7DFFFF);
  assert(CtDialogueAssetId(0x7E0000)==-1);
  assert(CtDialogueAssetId(0x7FFFFF)==-1);
  assert(CtDialogueAssetId(0x008000)==-1);
  assert(CtDialogueAssetId(0xBFFFFF)==-1);
  assert(CtDialogueAssetId(0x1000000)==-1);
  puts("10 controles de identificador de dialogo: OK");
  return 0;
}
