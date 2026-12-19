#!/usr/bin/env python3
"""Offline HD frame authoring. No ROM, no runtime activation, no game assets."""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path
from PIL import Image, ImageDraw

MAX_SIDE = 8192
MAX_PIXELS = 32 * 1024 * 1024
NAME = re.compile(r"[a-zA-Z0-9_-]{1,64}\Z")


def integer(value, low, high, label):
    if type(value) is not int or not low <= value <= high:
        raise ValueError(f"{label}: expected integer {low}..{high}")
    return value


def pair(value, label, low=-8192, high=8192):
    if not isinstance(value, list) or len(value) != 2:
        raise ValueError(f"{label}: expected [x,y]")
    return tuple(integer(v, low, high, label) for v in value)


def load_layout(path):
    data = json.loads(Path(path).read_text(encoding="utf-8"))
    if not isinstance(data, dict) or data.get("format") != "trs-frame-layout/1":
        raise ValueError("unsupported layout format")
    k = integer(data.get("factor"), 2, 4, "factor")
    if k not in (2, 4):
        raise ValueError("factor must be 2 or 4")
    w, h = pair(data.get("size"), "atlas size", 1, MAX_SIDE // k)
    if w * h * k * k > MAX_PIXELS:
        raise ValueError("atlas pixel budget exceeded")
    frames = data.get("frames")
    if not isinstance(frames, list) or not 1 <= len(frames) <= 4096:
        raise ValueError("expected 1..4096 frames")
    seen = set()
    occupied = Image.new("1", (w, h))
    draw = ImageDraw.Draw(occupied)
    for f in frames:
        if not isinstance(f, dict):
            raise ValueError("invalid frame")
        name = f.get("id")
        if not isinstance(name, str) or not NAME.fullmatch(name) or name.lower() in seen:
            raise ValueError("invalid or duplicate frame id")
        seen.add(name.lower())
        rect = f.get("rect")
        if not isinstance(rect, list) or len(rect) != 4:
            raise ValueError(f"{name}: rect must be [x,y,w,h]")
        x, y, fw, fh = [integer(v, 0, MAX_SIDE, name) for v in rect]
        if fw < 1 or fh < 1 or x + fw > w or y + fh > h:
            raise ValueError(f"{name}: outside atlas")
        if occupied.crop((x, y, x + fw, y + fh)).getbbox():
            raise ValueError(f"{name}: rect overlaps another frame")
        draw.rectangle((x, y, x + fw - 1, y + fh - 1), fill=1)
        pair(f.get("anchor"), f"{name}: anchor")
        integer(f.get("duration_ms"), 10, 10000, f"{name}: duration_ms")
    return data


def new_dir(path):
    path = Path(path)
    path.mkdir(parents=True, exist_ok=False)
    return path


def box(f, k):
    x, y, w, h = f["rect"]
    return x*k, y*k, (x+w)*k, (y+h)*k


def read_art(path, size):
    with Image.open(path) as im:
        if im.format != "PNG" or im.size != size or im.mode != "RGBA":
            raise ValueError(f"{path.name}: use RGBA PNG {size[0]}x{size[1]} (no auto-resize)")
        art = im.copy()
    alpha = art.getchannel("A")
    if not alpha.getbbox():
        raise ValueError(f"{path.name}: empty frame")
    if alpha.getextrema()[0] != 0:
        raise ValueError(f"{path.name}: missing fully transparent background")
    return art


def templates(layout, dest):
    k = layout["factor"]
    dest = new_dir(dest)
    art = dest / "frames"
    art.mkdir()
    w, h = layout["size"]
    guide = Image.new("RGB", (w*k, h*k), "#20283a")
    draw = ImageDraw.Draw(guide)
    for f in layout["frames"]:
        x, y, right, bottom = box(f, k)
        Image.new("RGBA", (right-x, bottom-y)).save(art / (f["id"] + ".png"))
        draw.rectangle((x, y, right-1, bottom-1), outline="#6ba9e8")
        ax, ay = f["anchor"]
        ax, ay = x+ax*k, y+ay*k
        if x <= ax < right and y <= ay < bottom:
            draw.line((max(x, ax-5), ay, min(right-1, ax+5), ay), fill="#ffcf70")
            draw.line((ax, max(y, ay-5), ax, min(bottom-1, ay+5)), fill="#ffcf70")
        draw.text((x+2, y+2), f["id"], fill="white")
    guide.save(dest / "guide.png")


def split(layout, atlas_path, dest):
    """Separate an already authored RGBA atlas without changing any pixels."""
    k = layout["factor"]
    w, h = layout["size"]
    with Image.open(atlas_path) as im:
        if im.format != "PNG" or im.mode != "RGBA" or im.size != (w*k, h*k):
            raise ValueError(f"atlas: use RGBA PNG {w*k}x{h*k}")
        atlas = im.copy()
    dest = new_dir(dest)
    for f in layout["frames"]:
        atlas.crop(box(f, k)).save(dest / (f["id"]+".png"))


def pack(layout, frames_dir, dest):
    k = layout["factor"]
    w, h = layout["size"]
    atlas = Image.new("RGBA", (w*k, h*k))
    frames = []
    records = []
    for f in layout["frames"]:
        x, y, right, bottom = box(f, k)
        art = read_art(Path(frames_dir) / (f["id"] + ".png"), (right-x, bottom-y))
        atlas.paste(art, (x, y))
        frames.append((f, art))
        records.append({**f, "pixel_rect": [x, y, right-x, bottom-y],
                        "pixel_anchor": [v*k for v in f["anchor"]],
                        "alpha_bbox": list(art.getchannel("A").getbbox())})
    # Align every frame on one common pivot, never stretch its art.
    left = min(-f["anchor"][0]*k for f, a in frames)
    top = min(-f["anchor"][1]*k for f, a in frames)
    right = max(a.width-f["anchor"][0]*k for f, a in frames)
    bottom = max(a.height-f["anchor"][1]*k for f, a in frames)
    pw, ph = right-left, bottom-top
    if min(pw, ph) < 1 or max(pw, ph) > MAX_SIDE or pw*ph*len(frames) > MAX_PIXELS:
        raise ValueError("preview pixel budget exceeded")
    preview = []
    for f, a in frames:
        canvas = Image.new("RGBA", (pw, ph), "#26364a")
        pos = (-f["anchor"][0]*k-left, -f["anchor"][1]*k-top)
        canvas.alpha_composite(a, pos)
        preview.append(canvas.convert("RGB"))
    dest = new_dir(dest)
    atlas_file = dest / "atlas.png"
    atlas.save(atlas_file)
    preview[0].save(dest / "preview.gif", save_all=True, append_images=preview[1:],
                    duration=[f["duration_ms"] for f, a in frames], loop=0, disposal=2)
    result = {"format": "trs-frame-art/1", "runtime_compatible": False,
              "factor": k, "size": [w,h], "pixel_size": [w*k,h*k],
              "atlas_sha256": hashlib.sha256(atlas_file.read_bytes()).hexdigest(),
              "preview_pivot": [-left, -top], "frames": records}
    (dest / "manifest.json").write_text(json.dumps(result, indent=2)+"\n", encoding="utf-8")
    return result


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest="command", required=True)
    t = sub.add_parser("templates")
    t.add_argument("layout")
    t.add_argument("output")
    s = sub.add_parser("split")
    s.add_argument("layout")
    s.add_argument("atlas")
    s.add_argument("output")
    c = sub.add_parser("pack")
    c.add_argument("layout")
    c.add_argument("frames")
    c.add_argument("output")
    a = p.parse_args()
    try:
        layout = load_layout(a.layout)
        if a.command == "templates":
            templates(layout, a.output)
        elif a.command == "split":
            split(layout, a.atlas, a.output)
        else:
            result = pack(layout, a.frames, a.output)
            print(f"{len(result['frames'])} frames; atlas and preview saved; runtime disabled")
        return 0
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print(f"sprite-studio: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
