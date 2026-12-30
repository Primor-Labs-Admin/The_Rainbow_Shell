"""Editor matricial X2/X4/X8, sem interface. Cada (célula, escala) é um documento independente em disco:

    <catálogo>/edicao/x<N>/<chave>/doc.json  camada_*.png  imagem.png  historico/*.zip

Toda operação grava na hora (salvamento automático) e entra no histórico (desfazer/refazer, inclusive depois de
fechar). O original do catálogo nunca é alterado.
"""
import hashlib
import io
import json
import os
import shutil
import zipfile
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw

from . import production, taxonomy as tx
from .safety import slug

SCALES = (2, 4, 8)
HISTORY_LIMIT = 100
CLEAR = (0, 0, 0, 0)


def upscale(im, factor):
    return im.resize((im.width * factor, im.height * factor), Image.Resampling.NEAREST)


def reduce(im, factor, method="maioria"):
    """Redução por blocos factor×factor sem criar cores: 'vizinho' (amostra central) ou 'maioria' (cor mais
    frequente do bloco; empate = a da célula mais próxima do centro)."""
    if factor == 1:
        return im.copy()
    if im.width % factor or im.height % factor:
        raise ValueError("dimensões não são múltiplas do fator de redução")
    out = Image.new("RGBA", (im.width // factor, im.height // factor))
    src, dst = im.load(), out.load()
    order = sorted(((x, y) for x in range(factor) for y in range(factor)),
                   key=lambda p: (abs(p[0] - factor // 2) + abs(p[1] - factor // 2), p[1], p[0]))
    for y in range(out.height):
        for x in range(out.width):
            if method == "vizinho":
                dst[x, y] = src[x * factor + factor // 2, y * factor + factor // 2]
                continue
            count = {}
            for dx, dy in order:
                c = src[x * factor + dx, y * factor + dy]
                c = CLEAR if c[3] == 0 else c
                count[c] = count.get(c, 0) + 1
            dst[x, y] = max(count, key=count.get)
    return out


def _png(im):
    b = io.BytesIO()
    im.save(b, "PNG")
    return b.getvalue()


def _load(raw):
    with Image.open(io.BytesIO(raw)) as im:
        return im.convert("RGBA")


def _write(path, data):
    tmp = path.with_suffix(path.suffix + ".tmp")
    tmp.write_bytes(data)
    os.replace(tmp, path)


def cell_dir(archive, cell, scale):
    key = slug(cell)[-40:] + "_" + hashlib.sha256(cell.encode()).hexdigest()[:12]
    return Path(archive.root) / "edicao" / f"x{scale}" / key


class Document:
    def __init__(self, archive, frame_id, scale, cell=None):
        if scale not in SCALES:
            raise ValueError("escala de edição: 2, 4 ou 8")
        self.archive, self.frame_id, self.scale = archive, frame_id, scale
        self.cell = cell or production.canonical(archive, frame_id)   # duplicados dividem o trabalho
        self.dir = cell_dir(archive, self.cell, scale)
        f = archive.frame(frame_id)
        self.anchor = None if f["anchor"] is None else [f["anchor"][0] * scale, f["anchor"][1] * scale]
        self.reference = upscale(archive.open_image(f["image"]), scale)
        self.logical_size = (self.reference.width // scale, self.reference.height // scale)
        self.size = self.reference.size
        self.selection = None                                    # máscara "L"; None = tudo
        self.method, self.modified = "manual", None
        if (self.dir / "doc.json").is_file():
            self._read()
        else:
            self.layers = [{"name": "base", "visible": True, "opacity": 1.0, "image": self.reference.copy()}]
            self.active, self.state, self.palette = 0, "rascunho", self._colors()
            self.undo_stack, self.redo_stack, self.serial = [], [], 0

    def _colors(self):
        colors = self.reference.getcolors(1 << 16) or []
        return [list(c) for _, c in sorted(colors, reverse=True) if c[3]][:256]

    # persistência --------------------------------------------------------
    def _meta(self):
        return {"frame": self.frame_id, "cell": self.cell, "scale": self.scale, "size": list(self.size),
                "active": self.active, "state": self.state, "palette": self.palette, "method": self.method,
                "layers": [{k: l[k] for k in ("name", "visible", "opacity")} for l in self.layers]}

    def _pack(self):
        b = io.BytesIO()
        with zipfile.ZipFile(b, "w", zipfile.ZIP_DEFLATED) as z:
            z.writestr("doc.json", json.dumps(self._meta()))
            for i, l in enumerate(self.layers):
                z.writestr(f"camada_{i}.png", _png(l["image"]))
        return b.getvalue()

    def _apply(self, meta, images):
        if tuple(meta["size"]) != self.size:
            raise ValueError("o documento salvo não tem o tamanho do original atual")
        self.layers = [{**l, "image": im} for l, im in zip(meta["layers"], images)]
        self.active, self.state, self.palette = meta["active"], meta["state"], meta["palette"]
        self.method = meta.get("method", "manual")

    def _unpack(self, raw):
        with zipfile.ZipFile(io.BytesIO(raw)) as z:
            meta = json.loads(z.read("doc.json"))
            self._apply(meta, [_load(z.read(f"camada_{i}.png")) for i in range(len(meta["layers"]))])

    def _read(self):
        meta = json.loads((self.dir / "doc.json").read_text(encoding="utf-8"))
        self._apply(meta, [_load((self.dir / f"camada_{i}.png").read_bytes()) for i in range(len(meta["layers"]))])
        self.undo_stack, self.redo_stack, self.serial = meta["undo"], meta["redo"], meta["serial"]

    def save(self):
        (self.dir / "historico").mkdir(parents=True, exist_ok=True)
        for i, l in enumerate(self.layers):
            _write(self.dir / f"camada_{i}.png", _png(l["image"]))
        flat = self.flatten()
        raw = _png(flat)
        _write(self.dir / "imagem.png", raw)
        self.modified = production.now()
        meta = {**self._meta(), "modified": self.modified, "image_sha256": hashlib.sha256(raw).hexdigest(),
                "pristine": flat.tobytes() == self.reference.tobytes(), "undo": self.undo_stack, "redo": self.redo_stack, "serial": self.serial}
        _write(self.dir / "doc.json", json.dumps(meta, indent=1).encode())
        keep = set(self.undo_stack) | set(self.redo_stack)
        for p in (self.dir / "historico").glob("*.zip"):
            if p.name not in keep:
                p.unlink()
        production.touch(self.archive.root)

    def _snapshot(self):
        self.serial += 1
        name = f"{self.serial:06d}.zip"
        (self.dir / "historico").mkdir(parents=True, exist_ok=True)
        _write(self.dir / "historico" / name, self._pack())
        return name

    def commit(self, change):
        """Executa uma alteração reversível e salva."""
        before, state_before = self._snapshot(), self._pack()
        try:
            change()
        except Exception:
            self._unpack(state_before)
            raise
        self.undo_stack = (self.undo_stack + [before])[-HISTORY_LIMIT:]
        self.redo_stack = []
        if self.state == "aprovado":                              # arte mudou: a aprovação não vale mais
            self.state = "em_revisao"
        self.save()

    def _travel(self, source, target):
        if not source:
            return False
        current = self._snapshot()
        name = source.pop()
        self._unpack((self.dir / "historico" / name).read_bytes())
        target.append(current)
        self.save()
        return True

    def undo(self):
        return self._travel(self.undo_stack, self.redo_stack)

    def redo(self):
        return self._travel(self.redo_stack, self.undo_stack)

    def set_state(self, state):
        if state not in tx.APPROVAL:
            raise ValueError("estado desconhecido")
        self.commit(lambda: None)
        self.state = state
        self.save()
        if state in ("aprovado", "rejeitado", "em_revisao"):
            production.log(self.archive.root, state, resource=production.resource_id(self.archive, self.frame_id),
                           scale=self.scale)

    # leitura -------------------------------------------------------------
    def flatten(self):
        out = Image.new("RGBA", self.size)
        for l in self.layers:
            if not l["visible"]:
                continue
            im = l["image"]
            if l["opacity"] < 1:
                im = im.copy()
                im.putalpha(im.getchannel("A").point(lambda a: round(a * l["opacity"])))
            out.alpha_composite(im)
        return out

    def pick(self, x, y):
        return self.flatten().getpixel((x, y))

    # seleção -------------------------------------------------------------
    def select_rect(self, x0, y0, x1, y1):
        m = Image.new("L", self.size)
        ImageDraw.Draw(m).rectangle((min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1)), fill=255)
        self.selection = m

    def select_free(self, points):
        m = Image.new("L", self.size)
        ImageDraw.Draw(m).polygon([tuple(p) for p in points], fill=255, outline=255)
        self.selection = m

    def deselect(self):
        self.selection = None

    # pintura -------------------------------------------------------------
    def _layer(self):
        return self.layers[self.active]["image"]

    def _paint(self, mask, color):
        if self.selection is not None:
            mask = ImageChops.multiply(mask, self.selection)
        self.commit(lambda: self._layer().paste(tuple(color), (0, 0), mask))

    def stroke(self, points, color, size=1, mirror=False):
        """Lápis (size=1), pincel (size>1) ou borracha (color=(0,0,0,0)). Sem suavização."""
        m = Image.new("L", self.size)
        d = ImageDraw.Draw(m)
        paths = [list(points)]
        if mirror:
            paths.append([(self.size[0] - 1 - x, y) for x, y in points])
        a, b = (size - 1) // 2, size // 2
        for path in paths:
            for p, q in zip(path, path[1:] or path):
                steps = max(abs(q[0] - p[0]), abs(q[1] - p[1]), 1)
                for i in range(steps + 1):
                    x = round(p[0] + (q[0] - p[0]) * i / steps)
                    y = round(p[1] + (q[1] - p[1]) * i / steps)
                    d.rectangle((x - a, y - a, x + b, y + b), fill=255)
        self._paint(m, color)

    def shape(self, kind, x0, y0, x1, y1, color, filled=False):
        if kind == "linha":
            return self.stroke([(x0, y0), (x1, y1)], color)
        m = Image.new("L", self.size)
        box = (min(x0, x1), min(y0, y1), max(x0, x1), max(y0, y1))
        fn = {"retangulo": ImageDraw.Draw(m).rectangle, "elipse": ImageDraw.Draw(m).ellipse}[kind]
        fn(box, fill=255 if filled else None, outline=255)
        self._paint(m, color)

    def fill(self, x, y, color):
        """Balde: região 4-conectada da mesma cor na camada ativa."""
        im = self._layer()
        px = im.load()
        w, h = im.size
        if not (0 <= x < w and 0 <= y < h):
            return
        target, seen, stack = px[x, y], set(), [(x, y)]
        m = Image.new("L", self.size)
        mp = m.load()
        sel = self.selection.load() if self.selection is not None else None
        while stack:
            cx, cy = stack.pop()
            if (cx, cy) in seen or not (0 <= cx < w and 0 <= cy < h) or px[cx, cy] != target \
                    or (sel and not sel[cx, cy]):
                continue
            seen.add((cx, cy))
            mp[cx, cy] = 255
            stack += [(cx + 1, cy), (cx - 1, cy), (cx, cy + 1), (cx, cy - 1)]
        self._paint(m, color)

    def clear_selection_pixels(self):
        self._paint(Image.new("L", self.size, 255), CLEAR)

    def copy_selection(self):
        out = Image.new("RGBA", self.size)
        out.paste(self._layer(), (0, 0), self.selection)
        return out

    def paste(self, image, dx=0, dy=0):
        def change():
            layer = Image.new("RGBA", self.size)
            layer.paste(image, (dx, dy))
            self.layers.append({"name": "colado", "visible": True, "opacity": 1.0, "image": layer})
            self.active = len(self.layers) - 1
        self.commit(change)

    def move(self, dx, dy):
        """Move a seleção (ou a camada inteira) na camada ativa."""
        def change():
            im = self._layer()
            mask = self.selection or Image.new("L", self.size, 255)
            piece = Image.new("RGBA", self.size)
            piece.paste(im, (0, 0), mask)
            im.paste(CLEAR, (0, 0), mask)
            moved = Image.new("RGBA", self.size)
            moved.paste(piece, (dx, dy))
            im.alpha_composite(moved)
            if self.selection is not None:
                m = Image.new("L", self.size)
                m.paste(mask, (dx, dy))
                self.selection = m
        self.commit(change)

    def flip(self, horizontal=True):
        how = Image.Transpose.FLIP_LEFT_RIGHT if horizontal else Image.Transpose.FLIP_TOP_BOTTOM
        self.commit(lambda: self.layers[self.active].__setitem__("image", self._layer().transpose(how)))

    # camadas e paleta ----------------------------------------------------
    def add_layer(self, name="camada"):
        def change():
            self.layers.insert(self.active + 1, {"name": name, "visible": True, "opacity": 1.0,
                                                 "image": Image.new("RGBA", self.size)})
            self.active += 1
        self.commit(change)

    def remove_layer(self):
        if len(self.layers) == 1:
            raise ValueError("o documento precisa de pelo menos uma camada")

        def change():
            del self.layers[self.active]
            self.active = max(0, self.active - 1)
        self.commit(change)

    def move_layer(self, delta):
        j = self.active + delta
        if 0 <= j < len(self.layers):
            def change():
                self.layers[self.active], self.layers[j] = self.layers[j], self.layers[self.active]
                self.active = j
            self.commit(change)

    def set_layer(self, **values):
        self.commit(lambda: self.layers[self.active].update(values))

    def add_color(self, color):
        if list(color) not in self.palette:
            self.commit(lambda: self.palette.append(list(color)))

    # transferência -------------------------------------------------------
    def replace(self, image, name):
        if image.size != self.size:
            raise ValueError("tamanho incompatível")

        def change():
            self.layers = [{"name": name, "visible": True, "opacity": 1.0, "image": image.copy()}]
            self.active = 0
        self.commit(change)

    def restore_reference(self):
        self.replace(self.reference, "base")


def transfer_preview(archive, frame_id, source, target, cell=None, method="maioria"):
    """Imagem que a cópia/redução produziria, sem gravar nada no destino."""
    if source == target:
        raise ValueError("origem e destino iguais")
    im = Document(archive, frame_id, source, cell).flatten()
    return upscale(im, target // source) if target > source else reduce(im, source // target, method)


def transfer(archive, frame_id, source, target, cell=None, method="maioria"):
    doc = Document(archive, frame_id, target, cell)
    doc.replace(transfer_preview(archive, frame_id, source, target, cell, method), f"de_x{source}")
    return doc


class Timeline:
    """Sequência de trabalho de uma animação (ou de um quadro solto), independente por escala.
    A animação importada não muda."""

    def __init__(self, archive, key, scale):
        self.archive, self.key, self.scale = archive, key, scale
        name = slug(key)[-40:] + "_" + hashlib.sha256(key.encode()).hexdigest()[:12]
        self.path = Path(archive.root) / "edicao" / f"x{scale}" / "_linhas" / f"{name}.json"
        if self.path.is_file():
            d = json.loads(self.path.read_text(encoding="utf-8"))
            self.steps, self.undo_stack, self.redo_stack = d["steps"], d["undo"], d["redo"]
        else:
            if key in archive.animations:
                source = archive.animation(key)["frames"]
            else:
                source = [{"frame": key, "duration_ms": None}]
            self.steps = [{"cell": production.canonical(archive, s["frame"]), "frame": s["frame"], "duration_ms": s["duration_ms"]} for s in source]
            self.undo_stack, self.redo_stack = [], []

    def save(self):
        self.path.parent.mkdir(parents=True, exist_ok=True)
        _write(self.path, json.dumps({"key": self.key, "scale": self.scale, "steps": self.steps,
                                      "undo": self.undo_stack, "redo": self.redo_stack}, indent=1).encode())

    def _remember(self):
        self.undo_stack = (self.undo_stack + [json.loads(json.dumps(self.steps))])[-HISTORY_LIMIT:]
        self.redo_stack = []

    def document(self, i):
        s = self.steps[i]
        return Document(self.archive, s["frame"], self.scale, s["cell"])

    def duplicate(self, i):
        """O quadro duplicado ganha um documento próprio, copiado do atual."""
        src = self.document(i)
        src.save()
        n = 2
        base = self.steps[i]["cell"].split("#")[0]
        while cell_dir(self.archive, f"{base}#{n}", self.scale).exists():
            n += 1
        new = {**self.steps[i], "cell": f"{base}#{n}"}
        dst = cell_dir(self.archive, new["cell"], self.scale)
        shutil.copytree(src.dir, dst)
        doc = Document(self.archive, new["frame"], self.scale, new["cell"])
        doc.undo_stack, doc.redo_stack = [], []
        doc.save()
        self._remember()
        self.steps.insert(i + 1, new)
        self.save()

    def remove(self, i):
        if len(self.steps) == 1:
            raise ValueError("a sequência precisa de um quadro")
        self._remember()
        del self.steps[i]
        self.save()

    def set_duration(self, i, ms):
        if not 10 <= ms <= 10000:
            raise ValueError("duração entre 10 e 10000 ms")
        self._remember()
        self.steps[i] = {**self.steps[i], "duration_ms": ms}
        self.save()

    def _travel(self, source, target):
        if not source:
            return False
        target.append(self.steps)
        self.steps = source.pop()
        self.save()
        return True

    def undo(self):
        return self._travel(self.undo_stack, self.redo_stack)

    def redo(self):
        return self._travel(self.redo_stack, self.undo_stack)


def light_table(timeline, i, previous=1, following=1, alpha=0.3):
    """Quadros vizinhos esmaecidos, alinhados pela âncora, sob o quadro atual."""
    cur = timeline.document(i)
    out = Image.new("RGBA", cur.size)
    offsets = [-d for d in range(1, previous + 1)] + list(range(1, following + 1))
    for d in offsets:
        if not 0 <= i + d < len(timeline.steps) or d == 0:
            continue
        other = timeline.document(i + d)
        im = other.flatten()
        im.putalpha(im.getchannel("A").point(lambda a: round(a * alpha)))
        dx = dy = 0
        if cur.anchor and other.anchor:
            dx, dy = cur.anchor[0] - other.anchor[0], cur.anchor[1] - other.anchor[1]
        layer = Image.new("RGBA", cur.size)
        layer.paste(im, (dx, dy))
        out.alpha_composite(layer)
    return out


def export_items(archive, keys, scale):
    """(caminho, bytes) de uma escala: PNG por quadro, spritesheet, GIF e manifesto com medidas lógicas."""
    for key in keys:
        line = Timeline(archive, key, scale)
        docs = [line.document(i) for i in range(len(line.steps))]
        folder = f"x{scale}/{slug(key)}_{hashlib.sha256(key.encode()).hexdigest()[:6]}"
        anchors = [d.anchor or [d.size[0] // 2, d.size[1]] for d in docs]
        left, top = max(a[0] for a in anchors), max(a[1] for a in anchors)
        w = left + max(d.size[0] - a[0] for d, a in zip(docs, anchors))
        h = top + max(d.size[1] - a[1] for d, a in zip(docs, anchors))
        sheet = Image.new("RGBA", (w * len(docs), h))
        frames, meta = [], []
        for i, (d, a, s) in enumerate(zip(docs, anchors, line.steps)):
            im = d.flatten()
            yield f"{folder}/quadros/{i:03d}.png", _png(im)
            c = Image.new("RGBA", (w, h))
            c.paste(im, (left - a[0], top - a[1]))
            sheet.paste(c, (i * w, 0))
            frames.append(c)
            meta.append({"file": f"quadros/{i:03d}.png", "frame": s["frame"], "cell": s["cell"],
                         "logical_size": list(d.logical_size), "size": list(d.size), "anchor": d.anchor,
                         "logical_anchor": archive.frame(s["frame"])["anchor"], "duration_ms": s["duration_ms"],
                         "state": d.state, "sheet_rect": [i * w, 0, w, h]})
        yield f"{folder}/spritesheet.png", _png(sheet)
        b = io.BytesIO()
        frames[0].save(b, "GIF", save_all=True, append_images=frames[1:], loop=0, disposal=2,
                       duration=[s["duration_ms"] or 100 for s in line.steps])
        yield f"{folder}/animacao.gif", b.getvalue()
        doc = {"format": "rainbow-grid", "version": 1, "key": key, "scale": scale, "runtime_compatible": False,
               "sheet_anchor": [left, top], "frames": meta}
        yield f"{folder}/manifesto.json", (json.dumps(doc, indent=1, ensure_ascii=False) + "\n").encode()
