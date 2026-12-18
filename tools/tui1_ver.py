#!/usr/bin/env python3
"""tui1_ver.py -- compose a native frame (PNG) with its TUI1 interface records into a preview PNG (DEV09 tests).

A reference rendering of the protocol (docs/TUI1.md) without Godot: Abalone-style panels and a smooth font
at 4x the logical picture. The Abalone (abalone/project/ui_abalone.gd) is the real renderer; this is for tests.
Usage: python3 -I tui1_ver.py FRAME.png FRAME.tui OUT.png [--dump]   |   python3 -I tui1_ver.py --dump FRAME.tui
"""
import struct, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

KEY = (255, 0, 254)
COLORS = {0: (237, 248, 247), 1: (130, 150, 160), 2: (255, 214, 120), 3: (124, 226, 223), 4: (232, 190, 110), 5: (255, 120, 120), 6: (196, 160, 231)}
FONTS = ["/usr/share/fonts/truetype/noto/NotoSans-Regular.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"]


def parse(raw):
    if raw[:4] != b"TUI1": raise ValueError("not TUI1")
    seq, sw, sh, screen, ver, n = struct.unpack_from("<IHHBBH", raw, 4)
    recs, p = [], 24
    for _ in range(n):
        t, a, b, c, x, y, w, h, v1, v2, ln, _r = struct.unpack_from("<BBBBhhhhHHHH", raw, p)
        text = raw[p + 20:p + 20 + ln].decode("utf-8", "replace"); p += 20 + ln
        recs.append(dict(type=t, a=a, b=b, c=c, x=x, y=y, w=w, h=h, v1=v1, v2=v2, text=text))
    return dict(seq=seq, space=(sw, sh), screen=screen, recs=recs)


def font(px):
    for f in FONTS:
        if Path(f).exists(): return ImageFont.truetype(f, px)
    return ImageFont.load_default()


def panel(d, r, k, alpha):
    x0, y0, x1, y1 = r[0] * k, r[1] * k, (r[0] + r[2]) * k, (r[1] + r[3]) * k
    c = 10
    pts = [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]
    d.polygon(pts, fill=(9, 19, 31, alpha), outline=(124, 226, 223, 200))
    d.line([(x0, y0 + c + 1), (x0, y1 - c - 1)], fill=(124, 226, 223, 255), width=3)


def main():
    args = [x for x in sys.argv[1:] if x != "--dump"]
    if "--dump" in sys.argv:
        u = parse(Path(args[-1] if len(args) == 1 else args[1]).read_bytes())
        print("seq", u["seq"], "space", u["space"], "screen", u["screen"], "records", len(u["recs"]))
        for r in u["recs"]: print(r)
        if len(args) < 3: return
    frame, tui, out = args[:3]
    u = parse(Path(tui).read_bytes())
    img = Image.open(frame).convert("RGB")
    sw, sh = u["space"]; k = 4
    W, H = sw * k, sh * k
    base = img.resize((W, H), Image.NEAREST).convert("RGBA")
    px = base.load()
    menu = u["screen"] == 1
    if menu:                                             # key colour -> transparent over the Abalone background
        bg = Image.new("RGBA", (W, H), (14, 22, 34, 255))
        under = ImageDraw.Draw(bg, "RGBA")
        for r in u["recs"]:
            if r["type"] == 1: panel(under, (r["x"], r["y"], r["w"], r["h"]), k, 235)
        data = base.getdata()
        base.putdata([(0, 0, 0, 0) if p[:3] == KEY else p for p in data])
        bg.alpha_composite(base); base = bg
    over = Image.new("RGBA", (W, H), (0, 0, 0, 0)); d = ImageDraw.Draw(over, "RGBA")
    for r in u["recs"]:
        if r["type"] == 1 and not menu: panel(d, (r["x"], r["y"], r["w"], r["h"]), k, max(40, r["b"]))
    for r in u["recs"]:
        t = r["type"]
        if t == 2:
            size = r["a"] or 8
            f = font(int(size * k * 0.95))
            col = COLORS.get(r["b"], COLORS[0])
            x, y = r["x"] * k, r["y"] * k
            if r["c"] == 1 and r["w"]: x = (r["x"] + r["w"]) * k - d.textlength(r["text"], font=f)
            elif r["c"] == 2 and r["w"]: x = (r["x"] + r["w"] / 2) * k - d.textlength(r["text"], font=f) / 2
            d.text((x, y - size * k * 0.12), r["text"], font=f, fill=col + (255,))
        elif t == 3:
            x, y = r["x"] * k, r["y"] * k
            if r["a"] == 3:   # seta de rolagem: sobe
                d.polygon([(x + 4 * k, y + 0.8 * k), (x + 7.6 * k, y + 6.4 * k), (x + 0.4 * k, y + 6.4 * k)], fill=(124, 226, 223, 255))
            elif r["a"] == 4:   # seta de rolagem: desce
                d.polygon([(x + 4 * k, y + 7.2 * k), (x + 7.6 * k, y + 1.6 * k), (x + 0.4 * k, y + 1.6 * k)], fill=(124, 226, 223, 255))
            else:
                d.polygon([(x, y), (x + 6 * k, y + 4 * k), (x, y + 8 * k)], fill=(124, 226, 223, 255))
        elif t == 4:
            x, y, w = r["x"] * k, r["y"] * k, r["w"] * k
            col = {0: (90, 220, 170), 1: (110, 160, 240), 2: (196, 160, 231)}.get(r["a"], (200, 200, 200))
            d.rectangle([x, y, x + w, y + 2 * k], fill=(60, 80, 95, 200))
            if r["v2"]: d.rectangle([x, y, x + w * min(1, r["v1"] / r["v2"]), y + 2 * k], fill=col + (255,))
        elif t == 5:
            x, y = r["x"] * k, r["y"] * k
            if r["v1"] >= 0x30:   # 1.1.0: the new interfaces' own icons (16x16; the speed-strip ends 16x8), as a plain box
                hh = 8 if r["v1"] >= 0x4C else 16
                d.rectangle([x + k, y + k, x + 15 * k, y + (hh - 1) * k], outline=(124, 226, 223, 255), width=2)
            else:
                d.rectangle([x + k, y + k, x + 7 * k, y + 7 * k], outline=(232, 190, 110, 255), width=2)
        elif t == 6:              # 1.1.0: character art (a = 0 face, 1 whole figure; v1 = character), as a labelled box
            x, y = r["x"] * k, r["y"] * k
            d.rectangle([x, y, x + r["w"] * k, y + r["h"] * k], outline=(229, 149, 197, 255), width=2)
            d.text((x + 2 * k, y + 2 * k), "%s%d" % ("R" if r["a"] == 0 else "C", r["v1"]), font=font(int(6 * k)), fill=(229, 149, 197, 255))
    base.alpha_composite(over)
    base.convert("RGB").save(out)


if __name__ == "__main__":
    main()
