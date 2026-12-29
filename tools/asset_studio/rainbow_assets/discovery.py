"""Descoberta (M01/M02): acha fontes autorizadas e pacotes numa pasta e gera o manifesto de identidade.

Reimportar não perde trabalho: os recursos são identificados pelo conteúdo.
"""
import json
import zipfile
from pathlib import Path

from . import importers, production as prod
from .safety import new_file


def discover(archive, folder, authorized=False):
    """Importa toda fonte com rainbow.json sob `folder` e lista a arte alternativa dos .trsmod achados."""
    if not authorized:
        raise PermissionError("confirme que você tem autorização para usar o material desta pasta")
    before, _ = prod.index(archive)
    before = set(before)
    report = {"fontes": [], "erros": [], "alternativas_existentes": {}}
    for manifest in sorted(Path(folder).rglob("rainbow.json")):
        try:
            importers.import_path(archive, manifest.parent, authorized=True)
            report["fontes"].append(str(manifest.parent))
        except (OSError, ValueError, KeyError) as exc:
            report["erros"].append(f"{manifest.parent}: {exc}")
    archive.save()
    after = set(prod.index(archive)[0])
    report["recursos_novos"] = len(after - before)
    report["grupos_duplicados"] = len(archive.duplicates())
    for pack in sorted(Path(folder).rglob("*.trsmod")):
        try:
            with zipfile.ZipFile(pack) as z:
                for name in z.namelist():
                    if name.endswith("/alt/indice.json") and z.getinfo(name).file_size < 32 << 20:
                        for r in json.loads(z.read(name))["recursos"]:
                            if r["id"] in after:
                                report["alternativas_existentes"].setdefault(r["id"], []).extend(
                                    f"{pack.name}: X{k}" for k in sorted(r["files"]))
        except (OSError, ValueError, KeyError, zipfile.BadZipFile) as exc:
            report["erros"].append(f"{pack.name}: {exc}")
    prod.log(archive.root, "importacao", count=report["recursos_novos"])
    return report


def identity_manifest(archive, dest):
    """Um registro por recurso: identidade, uso em animações, medidas, origem, versões e estados."""
    b = prod.Board(archive)
    uses = {}
    for aid in archive.animations:
        anim = archive.animation(aid)
        for n, step in enumerate(anim["frames"]):
            uses.setdefault(b.of[step["frame"]], []).append(
                {"animation": aid, "index": n, "duration_ms": step["duration_ms"], "orientation": anim["orientation"]})
    out = []
    for rid, frames in sorted(b.resources.items()):
        first = archive.frame(frames[0])
        meta = archive.images[first["image"]]
        out.append({
            "id": rid, "category": b.category[rid], "entity": b.entity[rid],
            "logical_size": [meta["width"], meta["height"]], "sha256": first["image"],
            "frames": [{"id": f, "anchor": archive.frame(f)["anchor"], "offset": archive.frame(f)["offset"],
                        "orientation": archive.frame(f)["orientation"], "source": archive.frame(f)["source"],
                        "layers": [{k: v for k, v in l.items() if k != "image"}
                                   for l in archive.frame(f)["layers"]]} for f in frames],
            "animations": uses.get(rid, []),
            "alternatives": {f"x{k}": {"state": s["state"], "sha256": s["image"], "modified": s["modified"],
                                       "size": [meta["width"] * k, meta["height"] * k]}
                             for k in prod.SCALES if (s := b.status.get((rid, k)))}})
    dest = new_file(dest)
    dest.write_text(json.dumps({"format": "rainbow-identity", "version": 1, "resources": out},
                               ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    return len(out)
