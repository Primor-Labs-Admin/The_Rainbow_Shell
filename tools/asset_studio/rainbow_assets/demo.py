"""Fixtures 100% originais (formas geométricas desenhadas por código) para teste e demonstração."""
import json
import math
from pathlib import Path

from PIL import Image, ImageDraw

from .safety import new_output

PALETTE = [(0, 0, 0), (36, 40, 74), (255, 122, 89), (255, 209, 102), (6, 214, 160), (17, 138, 178),
           (162, 89, 255), (245, 245, 250)]


def canvas(w, h):
    im = Image.new("P", (w, h), 0)
    im.putpalette([v for c in PALETTE for v in c])
    im.info["transparency"] = 0
    return im, ImageDraw.Draw(im)


def build(dest):
    """Gera uma fonte rainbow-source: um boneco-concha, um brilho em camadas e um ladrilho."""
    dest = new_output(dest)

    def save(im, name):
        im.save(dest / name)
        return name

    walk = []
    for i, step in enumerate((0, 3, 0, -3)):
        im, d = canvas(24, 32)
        bob = 0 if step else 1
        d.ellipse((5, 3 + bob, 18, 16 + bob), fill=2, outline=1)
        d.arc((7, 5 + bob, 16, 14 + bob), 200, 340, fill=3)
        d.rectangle((8, 17 + bob, 15, 25), fill=5, outline=1)
        d.line((10, 25, 10 - step, 30), fill=1, width=2)
        d.line((13, 25, 13 + step, 30), fill=1, width=2)
        d.point((9, 9 + bob), fill=7)
        walk.append(save(im, f"andar_{i}.png"))
    core, d = canvas(8, 8)
    d.ellipse((1, 1, 6, 6), fill=3, outline=7)
    ray, d = canvas(8, 8)
    d.line((0, 3, 7, 3), fill=6, width=2)
    save(core, "nucleo.png")
    save(ray, "raio.png")
    spell = []
    for i in range(6):
        r = 5 + i * 2
        layers = [{"file": "nucleo.png", "x": -4, "y": -4, "name": "nucleo", "z": 10}]
        for j in range(4):
            a = j * math.pi / 2 + i * 0.3
            layers.append({"file": "raio.png", "x": round(math.cos(a) * r) - 4, "y": round(math.sin(a) * r) - 4,
                           "name": f"raio_{j}", "flip_h": j > 1, "z": j})
        spell.append({"layers": layers, "duration_ms": 80})
    tile, d = canvas(16, 16)
    d.rectangle((0, 0, 15, 15), fill=4)
    for p in ((2, 3), (9, 6), (5, 12), (13, 13)):
        d.line((p[0], p[1], p[0], p[1] - 2), fill=5)
    save(tile, "grama.png")
    frames = [{"file": f, "anchor": [12, 31], "duration_ms": 140} for f in walk]
    doc = {"format": "rainbow-source", "version": 1, "namespace": "demo", "gaps": ["Fonte de demonstração."],
           "entities": [
               {"id": "concha", "name": "Concha", "category": "01_Personagens",
                "palettes": {"noite": [list(c) for c in PALETTE[:2]] + [[89, 110, 255]] +
                             [list(c) for c in PALETTE[3:]]},
                "animations": [
                    {"name": "caminhada", "activity": "Exploracao/Caminhada", "orientation": "frente",
                     "frames": frames},
                    {"name": "repouso", "activity": "Exploracao/Repouso", "orientation": "frente",
                     "frames": [frames[0]]}]},
               {"id": "brilho", "name": "Brilho", "category": "08_Magias", "animations": [
                   {"name": "execucao", "activity": "Habilidades/Execucao",
                    "frames": [{**f, "anchor": [0, 0]} for f in spell]}]},
               {"id": "grama", "name": "Grama", "category": "12_Tilesets", "animations": [
                   {"name": "base", "frames": [{"file": "grama.png"}]}]},
           ]}
    (dest / "rainbow.json").write_text(json.dumps(doc, indent=1) + "\n", encoding="utf-8")
    return dest


def build_hd(archive, dest, factor=4):
    """Alternativas de demonstração: ampliação por vizinho do próprio desenho sintético."""
    from . import hd
    dest = new_output(dest)
    for f in archive.frames_of("demo:concha"):
        im = archive.open_image(f["image"])
        p = Path(dest) / f"hd_{f['index']}.png"
        im.resize((im.width * factor, im.height * factor), Image.Resampling.NEAREST).save(p)
        hd.attach(archive, f["id"], p, note="demonstração")
