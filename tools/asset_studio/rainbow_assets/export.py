"""Exportação local. Só escreve em destino novo; o catálogo e as fontes não mudam."""
import csv
import io
import json
import zipfile

from PIL import Image

from . import taxonomy as tx
from .compose import render_frame
from .safety import new_file, new_output, slug

SCALES = (1, 2, 4, 8, 16)
MAGENTA = (255, 0, 255, 255)
FIELDS = ["id", "entity", "entity_name", "category", "activity", "animations", "index", "width", "height",
          "orientation", "anchor", "offset", "duration_ms", "palette", "transparent", "source", "sha256",
          "confidence"]


def scaled(im, factor):
    if factor not in SCALES:
        raise ValueError("escala deve ser 1, 2, 4, 8 ou 16")
    return im if factor == 1 else im.resize((im.width * factor, im.height * factor), Image.Resampling.NEAREST)


def on_magenta(im):
    bg = Image.new("RGBA", im.size, MAGENTA)
    bg.alpha_composite(im)
    return bg


def png_bytes(im):
    b = io.BytesIO()
    im.save(b, "PNG")
    return b.getvalue()


def frame_png(archive, fid, factor=1, magenta=False):
    """1x sem magenta = cópia byte a byte (paleta, índices e transparência preservados)."""
    if factor == 1 and not magenta:
        return archive.image_path(archive.frame(fid)["image"]).read_bytes()
    with Image.open(archive.image_path(archive.frame(fid)["image"])) as im:
        im.load()
    if magenta:
        im = on_magenta(im.convert("RGBA"))
    return png_bytes(scaled(im, factor))


def aligned(archive, steps, factor=1, magenta=False):
    """Todos os quadros da sequência numa tela comum, alinhados pela âncora e deslocamento."""
    items = []
    for s in steps:
        f = archive.frame(s["frame"])
        im = render_frame(archive, s["frame"])
        ax, ay = f["anchor"] if f["anchor"] is not None else (im.width // 2, im.height)
        items.append((im, f["offset"][0] - ax, f["offset"][1] - ay))
    x0, y0 = min(x for _, x, _ in items), min(y for _, _, y in items)
    w = max(x + i.width for i, x, _ in items) - x0
    h = max(y + i.height for i, _, y in items) - y0
    out = []
    for im, x, y in items:
        c = Image.new("RGBA", (w, h), MAGENTA if magenta else (0, 0, 0, 0))
        c.alpha_composite(im, (x - x0, y - y0))
        out.append(scaled(c, factor))
    return out


def durations(steps, default=100):
    return [s["duration_ms"] or default for s in steps]


def spritesheet(archive, aid, factor=1, magenta=False, columns=8):
    a = archive.animation(aid)
    frames = aligned(archive, a["frames"], factor, magenta)
    w, h = frames[0].size
    cols = min(columns, len(frames))
    sheet = Image.new("RGBA", (w * cols, h * ((len(frames) + cols - 1) // cols)))
    rects = []
    for i, (im, s) in enumerate(zip(frames, a["frames"])):
        x, y = (i % cols) * w, (i // cols) * h
        sheet.paste(im, (x, y))
        rects.append({"frame": s["frame"], "rect": [x, y, w, h], "duration_ms": s["duration_ms"]})
    return sheet, {"animation": aid, "factor": factor, "frames": rects}


def animated_bytes(archive, aid, kind="gif", factor=1, magenta=False):
    """GIF guarda tempo em passos de 10 ms e 1 bit de transparência; WebP é sem perdas."""
    a = archive.animation(aid)
    frames = aligned(archive, a["frames"], factor, magenta)
    b = io.BytesIO()
    d = durations(a["frames"])
    if kind == "gif":
        frames[0].save(b, "GIF", save_all=True, append_images=frames[1:], duration=d, loop=0, disposal=2)
    elif kind == "webp":
        frames[0].save(b, "WEBP", save_all=True, append_images=frames[1:], duration=d, loop=0, lossless=True,
                       exact=True)
    else:
        raise ValueError("use gif ou webp")
    return b.getvalue()


def records(archive, frame_ids):
    users = {}
    for aid in sorted(archive.animations):
        a = archive.animation(aid)
        for s in a["frames"]:
            users.setdefault(s["frame"], []).append((a, s["duration_ms"]))
    out = []
    for fid in frame_ids:
        f = archive.frame(fid)
        e = archive.entity(f["entity"])
        m = archive.images[f["image"]]
        u = users.get(fid, [])
        acts = sorted({a["activity"] for a, _ in u}) or [f.get("activity", tx.UNKNOWN_ACTIVITY)]
        out.append({"id": fid, "entity": f["entity"], "entity_name": e["name"], "category": e["category"],
                    "activity": acts, "animations": sorted({a["id"] for a, _ in u}), "index": f["index"],
                    "width": m["width"], "height": m["height"], "orientation": f["orientation"],
                    "anchor": f["anchor"], "offset": f["offset"],
                    "duration_ms": sorted({d for _, d in u if d is not None}), "palette": m["palette"],
                    "transparent": m["transparent"], "source": f["source"], "sha256": f["image"],
                    "confidence": sorted({a["confidence"] for a, _ in u}) or [e["confidence"]]})
    return out


def manifest_json(recs):
    return json.dumps({"format": "rainbow-export", "version": 1, "frames": recs}, ensure_ascii=False,
                      indent=1) + "\n"


def manifest_csv(recs):
    s = io.StringIO()
    w = csv.DictWriter(s, FIELDS, lineterminator="\n")
    w.writeheader()
    for r in recs:
        w.writerow({k: json.dumps(v, ensure_ascii=False) if isinstance(v, (list, dict)) else
                    ("'" + v if isinstance(v, str) and v[:1] in "=+-@" else v) for k, v in r.items()})
    return s.getvalue()


def plan(archive, frame_ids=None, factor=1, magenta=False, sheets=True, animated=("gif",)):
    """Gera (caminho_relativo, bytes) da árvore Categoria/entidade/atividade/animação."""
    wanted = set(frame_ids if frame_ids is not None else archive.frames)
    placed, used_dirs = set(), {}

    def entity_dir(eid):
        e = archive.entity(eid)
        base = f"{e['category']}/{slug(e['name'])}"
        if used_dirs.setdefault(base, eid) != eid:
            base += "__" + slug(eid)
        return base

    for eid in sorted(archive.data["entities"]):
        root = entity_dir(eid)
        for a in archive.animations_of(eid):
            if not all(s["frame"] in wanted for s in a["frames"]):
                continue
            d = f"{root}/{a['activity']}/{slug(a['name'])}"
            for i, s in enumerate(a["frames"]):
                yield f"{d}/quadros/{i:03d}_{slug(s['frame'])}.png", frame_png(archive, s["frame"], factor, magenta)
                placed.add(s["frame"])
            if sheets:
                sheet, meta = spritesheet(archive, a["id"], factor, magenta)
                yield f"{d}/spritesheet.png", png_bytes(sheet)
                yield f"{d}/spritesheet.json", (json.dumps(meta, indent=1) + "\n").encode()
            for kind in animated:
                yield f"{d}/animacao.{kind}", animated_bytes(archive, a["id"], kind, factor, magenta)
        for f in archive.frames_of(eid):
            if f["id"] in wanted and f["id"] not in placed:
                yield f"{root}/quadros_avulsos/{slug(f['id'])}.png", frame_png(archive, f["id"], factor, magenta)
    recs = records(archive, sorted(wanted))
    yield "20_Metadados/manifesto.json", manifest_json(recs).encode()
    yield "20_Metadados/manifesto.csv", manifest_csv(recs).encode("utf-8")


def export_tree(archive, dest, **kw):
    dest = new_output(dest)
    n = 0
    for rel, data in plan(archive, **kw):
        p = dest / rel
        p.parent.mkdir(parents=True, exist_ok=True)
        with open(p, "xb") as fh:
            fh.write(data)
        n += 1
    return n


def write_zip(path, items):
    path = new_file(path)
    with zipfile.ZipFile(path, "x", zipfile.ZIP_DEFLATED) as z:
        for rel, data in items:
            info = zipfile.ZipInfo(rel, (2020, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    return path


def export_zip(archive, path, category=None, **kw):
    ids = None
    if category:
        ids = [f for f, v in archive.frames.items() if archive.entity(v["entity"])["category"] == category]
        if not ids:
            raise ValueError(f"categoria sem quadros: {category}")
    return write_zip(path, plan(archive, ids, **kw))


def export_all_zips(archive, dest, **kw):
    """Um ZIP por categoria com conteúdo e um consolidado."""
    dest = new_output(dest)
    cats = sorted({archive.entity(v["entity"])["category"] for v in archive.frames.values()})
    out = [export_zip(archive, dest / f"{c}.zip", c, **kw) for c in cats]
    out.append(export_zip(archive, dest / "Rainbow_Shell_Asset_Archive_completo.zip", **kw))
    return out
