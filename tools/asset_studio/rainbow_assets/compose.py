"""Composição de camadas (posição, espelhamento, ordem, visibilidade, troca de paleta)."""
from PIL import Image


def recolor(path, palette):
    """Aplica uma variação de paleta a um PNG indexado sem mudar índices nem transparência."""
    with Image.open(path) as im:
        if im.mode != "P":
            raise ValueError("variação de paleta exige PNG indexado")
        out = im.copy()
    base = out.getpalette()
    flat = [v for c in palette for v in c]
    out.putpalette((flat + base[len(flat):])[:len(base)])
    return out.convert("RGBA")


def layer_box(archive, layers):
    boxes = []
    for l in layers:
        m = archive.images[l["image"]]
        boxes.append((l["x"], l["y"], l["x"] + m["width"], l["y"] + m["height"]))
    return (min(b[0] for b in boxes), min(b[1] for b in boxes), max(b[2] for b in boxes), max(b[3] for b in boxes))


def compose(archive, layers, hidden=(), box=None, palette=None):
    """Desenha em ordem crescente de z (z maior fica na frente). Devolve (imagem, (x0, y0))."""
    box = box or layer_box(archive, layers)
    canvas = Image.new("RGBA", (box[2] - box[0], box[3] - box[1]))
    for i, l in sorted(enumerate(layers), key=lambda p: (p[1].get("z", p[0]), p[0])):
        if i in hidden:
            continue
        indexed = archive.images[l["image"]]["mode"] == "P"
        im = recolor(archive.image_path(l["image"]), palette) if palette and indexed \
            else archive.open_image(l["image"])
        if l.get("flip_h"):
            im = im.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
        if l.get("flip_v"):
            im = im.transpose(Image.Transpose.FLIP_TOP_BOTTOM)
        canvas.alpha_composite(im, (l["x"] - box[0], l["y"] - box[1]))
    return canvas, (box[0], box[1])


def render_frame(archive, fid, hidden=(), palette=None):
    f = archive.frame(fid)
    if f["layers"] and (hidden or palette):
        x, y = f.get("origin", [0, 0])
        w = archive.images[f["image"]]
        return compose(archive, f["layers"], hidden, (x, y, x + w["width"], y + w["height"]), palette)[0]
    if palette and archive.images[f["image"]]["mode"] == "P":
        return recolor(archive.image_path(f["image"]), palette)
    return archive.open_image(f["image"])
