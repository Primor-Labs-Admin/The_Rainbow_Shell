/* Export real compact renderer records from the existing data-free native test.
 * No ROM, game data, or save. The included fixture's ROM table is synthetic. */
#define main compact_regression_main
#include "ct_ui_batalha_compacta_test.c"
#undef main

static int dump(const char* dir, const char* name, unsigned seq) {
  char path[4096]; size_t bytes = 0;
  CtUiSetScreen(CT_UI_BATTLE);
  uint8_t* b = serialize(&bytes);
  if (!b || snprintf(path,sizeof path,"%s/%s.ui",dir,name) >= (int)sizeof path) { free(b); return 0; }
  for (int j=0;j<4;j++) b[4+j]=(uint8_t)(seq>>(8*j));
  /* Same mandatory logical dimensions as CtUiWrite. */
  le16(b + 8, g_spaceW); le16(b + 10, g_spaceH);
  FILE* f=fopen(path,"wb");
  int ok=f && fwrite(b,1,bytes,f)==bytes;
  if(f && fclose(f)) ok=0;
  free(b);
  return ok;
}
int main(int argc,char**argv) {
  if(argc!=2 || !CtUiOn() || !CtUiBattleCompact()) return 2;
  fight(); openWindow(0,0);
  CtUiBattleHud h=hud(0x0CC0,120,150);
  publish(&h);
  if(!dump(argv[1],"commands",1)) return 1;
  mem[0x9609]=1; publish(&h); CtUiCursor(80,80,CT_UI_K_TARGET);
  if(!dump(argv[1],"attack",2)) return 1;
  mem[0x95DB]=1; mem[0x9EE3]=2;
  g_rom[0x0C15C4+2*11]=0xB3; g_rom[0x0C15C4+2*11+1]=0xA4;
  g_localized=1; publish(&h); CtUiCursor(80,80,CT_UI_K_TARGET);
  if(!dump(argv[1],"tech",3)) return 1;
  g_localized=0; mem[0x9EE3]=0x39;
  g_rom[0x0C15C4+0x39*11]=0xA3; g_rom[0x0C15C4+0x39*11+1]=0xB4;
  publish(&h); CtUiCursor(80,80,CT_UI_K_TARGET);
  if(!dump(argv[1],"combo",4)) return 1;
  mem[0x95DB]=2; mem[0x9F35]=5;
  g_rom[0x0C0B5E + 5*11+1]=0xA8; g_rom[0x0C0B5E + 5*11+2]=0xB3;
  h.src=0x0E80; publish(&h); CtUiCursor(80,80,CT_UI_K_TARGET);
  if(!dump(argv[1],"item",5)) return 1;
  mem[0x9609]=0; publish(&h);
  if(!dump(argv[1],"cancel",6)) return 1;
  mem[0x95D5]=0xFF; mem[0x95DB]=0; publish(&h);
  if(!dump(argv[1],"confirm",7)) return 1;
  puts("R05 native fixture export: seven frames");
  return 0;
}
