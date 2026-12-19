/* TE-15 journal packet: the chapter and era names travel as UTF-8 (the player's language), ASCII as before.
 * cc -std=c11 -Wall -Wextra -Werror -I motor/src motor/tests/ct_te_journal_test.c -o /tmp/ct_te_journal_test */
#include <stdio.h>
#include <string.h>
#include "ct_te_journal.h"

static int fails = 0;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

int main(void) {
  uint8_t flags[512]; memset(flags, 0, sizeof flags); flags[0] = 40;
  uint8_t pk[CT_JOURNAL_SIZE];

  /* accented names are kept byte for byte, the era too; the rest of the field is zero */
  CtTeJournalPacket(pk, 300, flags, "Al\xC3\xA9m das Ru\xC3\xADnas", "Pr\xC3\xA9-hist\xC3\xB3ria");
  CHECK(!memcmp(pk, "TJR2", 4));
  CHECK(!strcmp((const char*)pk + 16, "Al\xC3\xA9m das Ru\xC3\xADnas"));
  CHECK(!strcmp((const char*)pk + 80, "Pr\xC3\xA9-hist\xC3\xB3ria"));
  CHECK(pk[16 + 18] == 0 && pk[80 + 14] == 0);

  /* plain ASCII, as before (control characters still become spaces) */
  CtTeJournalPacket(pk, 1, flags, "Beyond the Ruins", "Fu\ture");
  CHECK(!strcmp((const char*)pk + 16, "Beyond the Ruins"));
  CHECK(!strcmp((const char*)pk + 80, "Fu ure"));

  /* a name longer than its field is cut between characters: 62 letters + a two-byte letter would end in half of it */
  char longo[96]; memset(longo, 'a', 62); longo[62] = (char)0xC3; longo[63] = (char)0xA9; longo[64] = 'z'; longo[65] = 0;
  CtTeJournalPacket(pk, 1, flags, longo, NULL);
  CHECK(pk[16 + 61] == 'a');
  CHECK(pk[16 + 62] == 0 && pk[16 + 63] == 0);               /* the half letter is gone, not left behind */
  CHECK(strlen((const char*)pk + 16) == 62);
  /* ...and an ASCII name that just fits keeps 63 bytes */
  memset(longo, 'b', 70); longo[70] = 0;
  CtTeJournalPacket(pk, 1, flags, longo, NULL);
  CHECK(strlen((const char*)pk + 16) == 63);

  /* no names: empty fields; no flags: the "no data" form */
  CtTeJournalPacket(pk, 2, NULL, NULL, NULL);
  CHECK(pk[16] == 0 && pk[80] == 0);
  CHECK(pk[8] == 0 && pk[9] == 1 && pk[12] == 0);

  printf(fails ? "ct_te_journal_test: %d FAIL\n" : "ct_te_journal_test: OK\n", fails);
  return fails ? 1 : 0;
}
