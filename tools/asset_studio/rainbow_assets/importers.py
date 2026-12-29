"""Fontes genéricas: manifesto rainbow-source/1, pasta de PNGs e folha com layout trs-frame-layout/1."""
import io
import json
import re
from pathlib import Path

from PIL import Image

from . import taxonomy as tx
from .compose import compose
from .safety import sha256_file, slug, source_file

SOURCE_MANIFEST = "rainbow.json"


def natural(p):
    return [int(t) if t.isdigit() else t.lower() for t in re.split(r"(\d+)", p.name)]


def _ref(path, base):
    return {"file": Path(path).relative_to(base).as_posix(), "sha256": sha256_file(path)}


def import_path(archive, path, **kw):
    """Escolhe o importador. `authorized` é obrigatório: o usuário declara que pode usar o material."""
    if not kw.pop("authorized", False):
        raise PermissionError("confirme que você tem autorização para usar esta fonte")
    path = Path(path)
    if path.is_dir() and (path / SOURCE_MANIFEST).is_file():
        return import_manifest(archive, path)
    if path.is_dir():
        return import_folder(archive, path, kw.get("name"))
    if path.suffix == ".json":
        return import_sheet(archive, path, kw["sheet"], kw.get("name"))
    raise ValueError("fonte não reconhecida: use uma pasta de PNGs, uma pasta com rainbow.json ou um layout .json")


def import_manifest(archive, base):
    base = Path(base)
    doc = json.loads((base / SOURCE_MANIFEST).read_text(encoding="utf-8"))
    if doc.get("format") != "rainbow-source" or doc.get("version") != 1:
        raise ValueError("manifesto precisa ser rainbow-source versão 1")
    ns = slug(doc.get("namespace") or base.name)
    count = 0
    for ent in doc["entities"]:
        eid = f"{ns}:{slug(ent['id'])}"
        archive.add_entity(eid, ent.get("name", ent["id"]), ent.get("category", tx.UNKNOWN_CATEGORY),
                           "confirmada" if ent.get("category") in tx.CATEGORIES else "desconhecida",
                           {"namespace": ns})
        if ent.get("palettes"):
            archive.entities[eid]["palettes"] = ent["palettes"]
        shared, index = {}, 0
        for anim in ent.get("animations", []):
            steps = []
            for fr in anim["frames"]:
                key = json.dumps({k: v for k, v in fr.items() if k != "duration_ms"}, sort_keys=True)
                if key not in shared:
                    fid = f"{eid}:{slug(fr['id']) if 'id' in fr else 'f%04d' % index}"
                    if fid in archive.frames and fid in shared.values():
                        raise ValueError(f"id de quadro repetido com conteúdo diferente: {fid}")
                    layers, refs, origin = [], [], (0, 0)
                    if "layers" in fr:
                        for z, l in enumerate(fr["layers"]):
                            p = source_file(base, l["file"])
                            refs.append(_ref(p, base))
                            layers.append({"image": archive.add_png(p.read_bytes()), "x": l.get("x", 0),
                                           "y": l.get("y", 0), "z": l.get("z", z), "name": l.get("name", p.stem),
                                           "flip_h": bool(l.get("flip_h")), "flip_v": bool(l.get("flip_v"))})
                        im, origin = compose(archive, layers)
                        image = archive.add_image(im)
                    else:
                        p = source_file(base, fr["file"])
                        refs.append(_ref(p, base))
                        image = archive.add_png(p.read_bytes())
                    archive.add_frame(fid, eid, index, image, fr.get("anchor"), fr.get("offset", (0, 0)), layers,
                                      {"namespace": ns, "files": refs}, anim.get("orientation", "desconhecida"))
                    archive.frames[fid]["origin"] = list(origin)
                    shared[key] = fid
                    index += 1
                    count += 1
                steps.append({"frame": shared[key], "duration_ms": fr.get("duration_ms")})
            declared = anim.get("activity")
            activity, conf = (declared, "confirmada") if declared in tx.ALL_ACTIVITIES[:-1] \
                else tx.guess_activity(anim["name"])
            archive.add_animation(f"{eid}:{slug(anim['name'])}", eid, anim["name"], steps, activity, conf,
                                  anim.get("orientation", "desconhecida"))
    archive.sources[ns] = {"kind": "rainbow-source", "gaps": doc.get("gaps", []), "frames": count}
    return count


def import_folder(archive, base, name=None):
    """pasta/*.png = quadros sem sequência; pasta/<sub>/*.png = uma animação por subpasta."""
    base = Path(base)
    ns = slug(name or base.name)
    eid = f"{ns}:entidade"
    groups = [(d.name, sorted(d.glob("*.png"), key=natural)) for d in sorted(base.iterdir()) if d.is_dir()]
    loose = sorted(base.glob("*.png"), key=natural)
    if not loose and not any(f for _, f in groups):
        raise ValueError("nenhum PNG na fonte")
    archive.add_entity(eid, name or base.name, source={"namespace": ns})
    index = 0
    for group, files in [("", loose)] + groups:
        steps = []
        for p in files:
            p = source_file(base, p.relative_to(base))
            fid = f"{eid}:{slug(group + '_' + p.stem if group else p.stem)}"
            archive.add_frame(fid, eid, index, archive.add_png(p.read_bytes()),
                              source={"namespace": ns, "files": [_ref(p, base)]})
            steps.append({"frame": fid, "duration_ms": None})
            index += 1
        if group and steps:
            activity, conf = tx.guess_activity(group)
            archive.add_animation(f"{eid}:{slug(group)}", eid, group, steps, activity, conf)
    archive.sources[ns] = {"kind": "pasta", "gaps": [], "frames": index}
    return index


def import_sheet(archive, layout_path, sheet_path, name=None):
    """Folha na resolução LÓGICA descrita por um layout do Rainbow Sprite Studio (trs-frame-layout/1)."""
    doc = json.loads(Path(layout_path).read_text(encoding="utf-8"))
    if doc.get("format") != "trs-frame-layout/1":
        raise ValueError("layout precisa ser trs-frame-layout/1")
    raw = Path(sheet_path).read_bytes()
    sheet = Image.open(io.BytesIO(raw))
    if list(sheet.size) != doc["size"]:
        raise ValueError(f"a folha precisa ter {doc['size']}, tem {list(sheet.size)}")
    ns = slug(name or Path(sheet_path).stem)
    eid = f"{ns}:entidade"
    archive.add_entity(eid, name or ns, source={"namespace": ns})
    steps = []
    for i, f in enumerate(doc["frames"]):
        x, y, w, h = f["rect"]
        if x < 0 or y < 0 or w < 1 or h < 1 or x + w > sheet.width or y + h > sheet.height:
            raise ValueError(f"{f['id']}: retângulo fora da folha")
        fid = f"{eid}:{slug(f['id'])}"
        if fid in {s["frame"] for s in steps}:
            raise ValueError("id de quadro repetido no layout")
        archive.add_frame(fid, eid, i, archive.add_image(sheet.crop((x, y, x + w, y + h))), f.get("anchor"),
                          source={"namespace": ns, "rect": f["rect"],
                                  "files": [{"file": Path(sheet_path).name, "sha256": sha256_file(sheet_path)}]})
        steps.append({"frame": fid, "duration_ms": f.get("duration_ms")})
    archive.add_animation(f"{eid}:sequencia", eid, "sequencia", steps)
    archive.sources[ns] = {"kind": "folha", "gaps": [], "frames": len(steps)}
    return len(steps)
