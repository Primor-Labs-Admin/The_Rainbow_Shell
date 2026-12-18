#!/usr/bin/env bash
set -euo pipefail
T="$(mktemp -d)"
trap 'rm -rf "$T"' EXIT
TRS_EMBEDDED=1 TRS_UI_ABALONE=1 TRS_SESSION_DIR="$T" "$1" --ui-name-selftest
python3 - "$T" <<'PY'
import struct, sys
from pathlib import Path
for bri in (15,1,0):
    b=(Path(sys.argv[1])/f"name-{bri}").read_bytes()
    assert b[:4]==b"TUI1" and b[16]==bri+1 if bri else b[:4]==b"TUI1"
    n=struct.unpack_from("<H",b,14)[0]
    if not bri:
        assert n==0 and b[12]==0
        continue
    assert b[12]==1 and n==89
    p=24; records=[]
    for _ in range(n):
        t,a,col,align,x,y,w,h,v1,v2,ln,_=struct.unpack_from("<BBBBhhhhHHHH",b,p)
        txt=b[p+20:p+20+ln].decode("utf-8")
        records.append((t,a,x,y,txt))
        p+=20+ln
    assert p==len(b)
    assert not any("STALE" in r[4] for r in records)
    assert [(r[1],r[2],r[3]) for r in records if r[0]==3]==[(4,192,25),(3,192,49),(0,45,84)]
    assert "".join(r[4] for r in records if r[0]==2 and r[3]==40)=="Epoch"
print("TUI1 name modal records: passed")
PY
# 1.1.0: com os retratos novos pedidos (TRS_UI_RETRATOS=1) o retrato do jogo não é pintado e um registro de arte
# (tipo 6, retrato 48x48 do personagem) ocupa a caixa; o resto da tela do nome fica igual.
T2="$(mktemp -d)"
trap 'rm -rf "$T" "$T2"' EXIT
TRS_EMBEDDED=1 TRS_UI_ABALONE=1 TRS_UI_RETRATOS=1 TRS_SESSION_DIR="$T2" "$1" --ui-name-selftest
python3 - "$T2" <<'PY'
import struct, sys
from pathlib import Path
for bri in (15, 1, 0):
    b = (Path(sys.argv[1]) / f"name-{bri}").read_bytes()
    n = struct.unpack_from("<H", b, 14)[0]
    if not bri:
        assert n == 0
        continue
    p = 24; arte = []; textos = 0
    for _ in range(n):
        t, a, col, align, x, y, w, h, v1, v2, ln, _ = struct.unpack_from("<BBBBhhhhHHHH", b, p)
        if t == 6: arte.append((a, w, h, v1, col))
        if t == 2: textos += 1
        p += 20 + ln
    assert n == 90 and arte == [(0, 48, 48, 7, 0)], (n, arte)
print("TUI1 name modal with new portraits: passed")
PY
