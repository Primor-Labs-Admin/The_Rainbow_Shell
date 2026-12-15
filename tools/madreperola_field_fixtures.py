"""Original field/title fixtures, TUI1 wire format; no game data."""
import sys
from pathlib import Path
from PIL import Image, ImageDraw
from te_ui_teste import tui1, painel, texto, cursor, cena_campo

out=Path(sys.argv[1]); out.mkdir(parents=True,exist_ok=True)
cena_campo(Image,ImageDraw).save(out/"field.png")
pages={
 "dialog_pt":(0,[painel(8,136,240,80,1,230),texto(18,144,"Você está pronto?",12,0,0,27),
  texto(18,160,"Ação, coração e amanhã.",12,0,0,27),texto(40,192,"Sim",12,2,0,8),
  texto(136,192,"Não",12,1,0,8),cursor(28,194)]),
 "dialog_en":(0,[painel(8,136,240,80,1,230),texto(18,144,"Are you ready?",12,0,0,27),
  texto(18,160,"The bridge is open.",12,0,0,27),texto(40,192,"Yes",12,2,0,8),
  texto(136,192,"Not now",12,1,0,8),cursor(28,194)]),
 "place":(0,[painel(42,8,172,32,5),texto(42,15,"Bosque do Norte",16,4,2,21)]),
 "era":(3,[painel(42,84,172,48,5),texto(42,92,"Era antiga",16,4,2,21),
  texto(42,112,"Ancient era",8,0,2,21)]),
 "map_help":(0,[painel(8,184,240,32,3,210),texto(16,190,"Mapa — áreas visitadas",8,2,0,28),
  texto(16,202,"F7: alternar visualização",8,0,0,28)]),
 "bare":(0,[]),
}
for seq,(name,(screen,recs)) in enumerate(pages.items(),1):
 (out/(name+".ui")).write_bytes(tui1(seq,256,224,screen,recs))
f=bytearray(tui1(7,256,224,0,pages["dialog_pt"][1])); f[16]=1
(out/"fade.ui").write_bytes(f)
