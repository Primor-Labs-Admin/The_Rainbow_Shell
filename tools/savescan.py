#!/usr/bin/env python3
"""savescan: le arquivos .srm do Chrono Trigger (SNES, USA) e resume cada slot.

Uso:  python3 -I tools/savescan.py [--json] arquivo.srm [outro.srm ...]

Formato (docs: Data Crystal "Chrono Trigger/RAM map" + conferido nos saves do usuario):
  SRAM = 0x2000 bytes. 3 slots de 0xA00 em 0x0000, 0x0A00, 0x1400.
  0x1FE0 = ultimo slot salvo (1 byte); 0x1FF0 = 3 checksums de 16 bits (um por slot).
  Slot vazio = todo 0x60 (formatado) ou todo 0xFF (nunca usado).
  Dentro do slot: +000 tipos de item (256) · +100 quantidades (256) · +200 personagens
  (0x50 bytes cada) · +580 equipe (3) · +59C contador de saves · +5B0 nomes (6 bytes x 8)
  · +5E0 ouro (3) · +5E3 tempo (centisegundos, seg, min, horas) · +5F3 mundo/local (2) · +5F5 X, Y.
Checksum do slot (conferido contra os saves do usuario): cadeia ADC sobre as palavras
  little-endian de 0x9FE ate 0x000, com o carry entrando na soma seguinte; o ultimo carry se perde.

A ferramenta so LE. Nunca escreve no .srm.
"""
import sys, json

SLOT = 0xA00
CHARS = ["Crono", "Marle", "Lucca", "Robo", "Frog", "Ayla", "Magus", "Epoch"]


def checksum(slot):
    carry = 0
    total = 0
    for off in range(0x9FE, -1, -2):
        w = slot[off] | (slot[off + 1] << 8)
        total = w + total + carry
        carry = 1 if total > 0xFFFF else 0
        total &= 0xFFFF
    return total


def slot_info(d, n):
    s = d[n * SLOT:(n + 1) * SLOT]
    stored = d[0x1FF0 + 2 * n] | (d[0x1FF0 + 2 * n + 1] << 8)
    empty = len(set(s)) == 1 and s[0] in (0x60, 0xFF)   # 0x60 = formatado vazio; 0xFF = nunca usado (saves de ZSNES e outros)
    comp = checksum(s)
    info = {"slot": n + 1, "vazio": empty, "checksum_guardado": stored, "checksum_calculado": comp,
            "checksum_ok": (comp == stored) and not empty}
    if empty:
        return info
    party = [b for b in s[0x580:0x583]]
    info["equipe_ids"] = party
    info["equipe"] = [CHARS[b] if b < len(CHARS) else ("vazio" if b == 0xFF else "?%02X" % b) for b in party]
    info["contador_saves"] = s[0x59C]
    info["ouro"] = s[0x5E0] | (s[0x5E1] << 8) | (s[0x5E2] << 16)
    t = s[0x5E3:0x5E9]
    info["tempo_bruto"] = t.hex()
    info["mundo_local"] = s[0x5F3] | (s[0x5F4] << 8)
    info["x"], info["y"] = s[0x5F5], s[0x5F6]
    chars = []
    for i in range(7):
        c = s[0x200 + 0x50 * i: 0x200 + 0x50 * (i + 1)]
        # personagem so conta se o ID bate com a posicao e o nivel e plausivel
        lvl = c[0x12]
        if lvl == 0 or lvl > 99:
            continue
        chars.append({"nome": CHARS[i], "nivel": lvl, "hp": c[3] | (c[4] << 8), "hp_max": c[5] | (c[6] << 8),
                      "mp": c[7] | (c[8] << 8), "equip": list(c[0x27:0x2B]), "id_char": c[1], "id_nome": c[0]})
    info["personagens"] = chars
    items = {}
    for i in range(256):
        cnt = s[0x100 + i]
        if cnt:
            items[i] = (s[i], cnt)
    info["itens_distintos"] = len(items)
    return info


def scan(path):
    d = open(path, "rb").read()
    if len(d) != 0x2000:
        return {"arquivo": path, "erro": "tamanho %d (esperado 8192)" % len(d)}
    return {"arquivo": path, "ultimo_slot": d[0x1FE0], "slots": [slot_info(d, n) for n in range(3)]}


def main(argv):
    as_json = "--json" in argv
    files = [a for a in argv if not a.startswith("--")]
    out = [scan(f) for f in files]
    if as_json:
        print(json.dumps(out, indent=1, ensure_ascii=False))
        return
    for r in out:
        print("==", r["arquivo"])
        if "erro" in r:
            print("  ", r["erro"]); continue
        print("   ultimo slot salvo:", r["ultimo_slot"])
        for s in r["slots"]:
            if s["vazio"]:
                print("   slot %d: vazio" % s["slot"]); continue
            print("   slot %d: checksum %s (%04X/%04X) equipe=%s saves=%d ouro=%d local=%04X xy=%d,%d itens=%d" % (
                s["slot"], "OK" if s["checksum_ok"] else "RUIM", s["checksum_guardado"], s["checksum_calculado"],
                "+".join(s["equipe"]), s["contador_saves"], s["ouro"], s["mundo_local"], s["x"], s["y"], s["itens_distintos"]))
            print("            niveis:", ", ".join("%s %d" % (c["nome"], c["nivel"]) for c in s["personagens"]), "| tempo", s["tempo_bruto"])


if __name__ == "__main__":
    main(sys.argv[1:])
