"""O catálogo: catalog.json + images/<sha256>.png. Imagens são cópias; a origem nunca é tocada."""
import io
import json
import os
from pathlib import Path

from PIL import Image

from . import taxonomy as tx
from .safety import MAX_SIDE, inside, sha256_bytes

FORMAT = "rainbow-asset-archive"
VERSION = 2


class Archive:
    def __init__(self, root):
        self.root = Path(root)
        self.data = {"format": FORMAT, "version": VERSION, "entities": {}, "animations": {}, "frames": {},
                     "images": {}, "hd": {}, "overrides": {}, "sources": {}}
        self._stamp = None
        self.reload()

    def reload(self):
        """Relê o catálogo se outro processo o gravou (sem trocar de objeto)."""
        f = self.root / "catalog.json"
        if f.is_file() and f.stat().st_mtime_ns != self._stamp:
            self._stamp = f.stat().st_mtime_ns
            self.__dict__.pop("_prod_index", None)
            d = json.loads(f.read_text(encoding="utf-8"))
            if d.get("format") != FORMAT or d.get("version") != VERSION:
                raise ValueError(f"catálogo de outro formato/versão: {f}")
            self.data = d

    def __getattr__(self, name):
        data = self.__dict__.get("data", {})
        if name in data:
            return data[name]
        raise AttributeError(name)

    def save(self):
        self.root.mkdir(parents=True, exist_ok=True)
        tmp = self.root / "catalog.json.tmp"
        tmp.write_text(json.dumps(self.data, ensure_ascii=False, indent=1, sort_keys=True) + "\n", encoding="utf-8")
        os.replace(tmp, self.root / "catalog.json")
        self._stamp = (self.root / "catalog.json").stat().st_mtime_ns
        from .production import touch
        touch(self.root)

    # imagens ------------------------------------------------------------
    def add_png(self, raw):
        """Guarda os BYTES de um PNG (preserva paleta e transparência). Devolve o SHA-256."""
        sha = sha256_bytes(raw)
        if sha not in self.data["images"]:
            im = Image.open(io.BytesIO(raw))
            if im.format != "PNG" or max(im.size) > MAX_SIDE:
                raise ValueError("só PNG dentro do limite de tamanho")
            im.load()
            rgba = im.convert("RGBA")
            palette = None
            if im.mode == "P":
                p = im.getpalette()
                palette = [p[i:i + 3] for i in range(0, len(p), 3)]
            rel = f"images/{sha}.png"
            dest = self.root / rel
            dest.parent.mkdir(parents=True, exist_ok=True)
            if not dest.exists():
                dest.write_bytes(raw)
            self.data["images"][sha] = {
                "file": rel, "width": im.width, "height": im.height, "mode": im.mode, "palette": palette,
                "transparent": rgba.getchannel("A").getextrema()[0] < 255,
                "pixel_sha256": sha256_bytes(f"{rgba.size}".encode() + rgba.tobytes())}
        return sha

    def add_image(self, im):
        b = io.BytesIO()
        im.save(b, "PNG")
        return self.add_png(b.getvalue())

    def image_path(self, sha):
        p = self.root / self.data["images"][sha]["file"]
        if not inside(p, self.root):
            raise ValueError("caminho de imagem fora do catálogo")
        return p

    def open_image(self, sha):
        with Image.open(self.image_path(sha)) as im:
            return im.convert("RGBA")

    # registros ----------------------------------------------------------
    def add_entity(self, eid, name, category=tx.UNKNOWN_CATEGORY, confidence="desconhecida", source=None):
        if category not in tx.CATEGORIES:
            category, confidence = tx.UNKNOWN_CATEGORY, "desconhecida"
        self.data["entities"][eid] = {"id": eid, "name": name, "category": category, "confidence": confidence,
                                      "source": source or {}}

    def add_frame(self, fid, entity, index, image, anchor=None, offset=(0, 0), layers=None, source=None,
                  orientation="desconhecida"):
        self.data["frames"][fid] = {"id": fid, "entity": entity, "index": index, "image": image,
                                    "anchor": list(anchor) if anchor is not None else None,
                                    "offset": list(offset), "layers": layers or [], "source": source or {},
                                    "orientation": orientation, "reviewed": False}

    def add_animation(self, aid, entity, name, steps, activity=tx.UNKNOWN_ACTIVITY, confidence="desconhecida",
                      orientation="desconhecida"):
        if activity not in tx.ALL_ACTIVITIES:
            activity, confidence = tx.UNKNOWN_ACTIVITY, "desconhecida"
        self.data["animations"][aid] = {"id": aid, "entity": entity, "name": name, "activity": activity,
                                        "confidence": confidence, "orientation": orientation, "frames": steps}

    # leitura com as correções manuais por cima (sobrevivem a uma reimportação) --------------------------
    def entity(self, eid):
        return {**self.data["entities"][eid], **self.data["overrides"].get(eid, {})}

    def animation(self, aid):
        return {**self.data["animations"][aid], **self.data["overrides"].get(aid, {})}

    def frame(self, fid):
        return {**self.data["frames"][fid], **self.data["overrides"].get(fid, {})}

    def override(self, key, **values):
        if not any(key in self.data[k] for k in ("entities", "animations", "frames")):
            raise KeyError(key)
        if "category" in values and values["category"] not in tx.CATEGORIES:
            raise ValueError("categoria desconhecida")
        if "activity" in values and values["activity"] not in tx.ALL_ACTIVITIES:
            raise ValueError("atividade desconhecida")
        if "category" in values or "activity" in values:
            values["confidence"] = "manual"
        self.data["overrides"].setdefault(key, {}).update(values)

    def animations_of(self, eid):
        return [self.animation(a) for a in sorted(self.data["animations"])
                if self.data["animations"][a]["entity"] == eid]

    def frames_of(self, eid):
        return sorted((self.frame(f) for f, v in self.data["frames"].items() if v["entity"] == eid),
                      key=lambda f: (f["index"], f["id"]))

    def users_of_frame(self, fid):
        return sorted(a for a, v in self.data["animations"].items() if any(s["frame"] == fid for s in v["frames"]))

    def duplicates(self):
        """Quadros com pixels idênticos (vínculo preservado, nada é apagado)."""
        groups = {}
        for fid, f in self.data["frames"].items():
            groups.setdefault(self.data["images"][f["image"]]["pixel_sha256"], []).append(fid)
        return sorted(sorted(v) for v in groups.values() if len(v) > 1)
