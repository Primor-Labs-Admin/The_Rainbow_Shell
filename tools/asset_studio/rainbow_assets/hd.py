"""Alternativas em alta definição: versões, validação geométrica, aprovação e manifesto de substituição.

As medições são técnicas. Aprovação artística é sempre uma decisão registrada por uma pessoa.
"""
import json
from pathlib import Path

from PIL import Image, ImageChops

from . import taxonomy as tx
from .production import now
from .safety import new_file

FACTORS = (2, 4, 8, 16)


def attach(archive, fid, path, anchor=None, note=""):
    f = archive.frame(fid)
    base = archive.images[f["image"]]
    sha = archive.add_png(Path(path).read_bytes())
    m = archive.images[sha]
    k = m["width"] // base["width"]
    exact = k in FACTORS and m["width"] == base["width"] * k and m["height"] == base["height"] * k
    if anchor is None and f["anchor"] is not None and exact:
        anchor = [f["anchor"][0] * k, f["anchor"][1] * k]
    versions = archive.hd.setdefault(fid, [])
    versions.append({"version": len(versions) + 1, "image": sha, "factor": k if exact else None,
                     "anchor": anchor, "state": "rascunho", "note": note,
                     "modified": now()})
    return versions[-1]


def latest(archive, fid):
    v = archive.hd.get(fid)
    return v[-1] if v else None


def set_state(archive, fid, state, version=None):
    if state not in tx.APPROVAL:
        raise ValueError("estado desconhecido")
    v = archive.hd[fid][(version or len(archive.hd[fid])) - 1]
    if state == "aprovado" and (v["factor"] is None or v["anchor"] is None):
        raise ValueError("não dá para aprovar: falta tamanho múltiplo exato ou ponto de ancoragem")
    v["state"], v["modified"] = state, now()


def set_anchor(archive, fid, anchor, version=None):
    v = archive.hd[fid][(version or len(archive.hd[fid])) - 1]
    v["anchor"], v["state"] = [int(anchor[0]), int(anchor[1])], "em_revisao"


def _mask(im):
    return im.getchannel("A").point(lambda a: 255 if a >= 128 else 0)


def validate(archive, fid, version=None):
    f = archive.frame(fid)
    if not archive.hd.get(fid):
        return {"frame": fid, "problems": ["sem alternativa"]}
    v = archive.hd[fid][(version or len(archive.hd[fid])) - 1]
    base, alt = archive.open_image(f["image"]), archive.open_image(v["image"])
    r = {"frame": fid, "version": v["version"], "original_size": list(base.size), "hd_size": list(alt.size),
         "factor": v["factor"], "problems": []}
    k = v["factor"]
    if k is None:
        r["problems"].append("tamanho não é múltiplo exato 2x/4x/8x/16x do original")
        return r
    if not archive.images[v["image"]]["transparent"] and archive.images[f["image"]]["transparent"]:
        r["problems"].append("alternativa sem transparência")
    a = _mask(base.resize(alt.size, Image.Resampling.NEAREST))
    b = _mask(alt)
    inter = ImageChops.darker(a, b).histogram()[255]
    union = ImageChops.lighter(a, b).histogram()[255]
    r["silhouette_iou"] = round(inter / union, 4) if union else 1.0
    ba, bb = a.getbbox(), b.getbbox()
    if ba and bb:
        r["bbox_delta"] = [bb[i] - ba[i] for i in range(4)]
        r["proportion_ratio"] = [round((bb[2] - bb[0]) / (ba[2] - ba[0]), 3),
                                 round((bb[3] - bb[1]) / (ba[3] - ba[1]), 3)]
        if max(map(abs, r["bbox_delta"])) > 2 * k:
            r["problems"].append("caixa da silhueta difere mais de 2 pixels originais")
    else:
        r["problems"].append("quadro totalmente transparente")
    if f["anchor"] is not None:
        if v["anchor"] is None:
            r["problems"].append("sem ponto de ancoragem")
        else:
            r["anchor_delta"] = [v["anchor"][i] - f["anchor"][i] * k for i in (0, 1)]
            if max(map(abs, r["anchor_delta"])) >= k:
                r["problems"].append("ancoragem deslocada em 1 pixel original ou mais")
    return r


def jitter(archive, aid):
    """Oscilação: quanto a base-centro da silhueta (relativa à âncora) se move na HD além do que já se move no
    original, de um quadro para o seguinte. Em pixels originais."""
    steps = archive.animation(aid)["frames"]
    errors, missing = [], []
    for s in steps:
        f = archive.frame(s["frame"])
        v = latest(archive, s["frame"])
        if not v or not v["factor"] or v["anchor"] is None or f["anchor"] is None:
            missing.append(s["frame"])
            errors.append(None)
            continue
        a = _mask(archive.open_image(f["image"])).getbbox()
        b = _mask(archive.open_image(v["image"])).getbbox()
        if not a or not b:
            errors.append(None)
            continue
        k = v["factor"]
        errors.append((((b[0] + b[2]) / 2 - v["anchor"][0]) / k - ((a[0] + a[2]) / 2 - f["anchor"][0]),
                       (b[3] - v["anchor"][1]) / k - (a[3] - f["anchor"][1])))
    deltas = [round(max(abs(q[0] - p[0]), abs(q[1] - p[1])), 3)
              for p, q in zip(errors, errors[1:] + errors[:1]) if p and q]
    sizes = {latest(archive, s["frame"])["factor"] for s in steps if latest(archive, s["frame"])}
    return {"animation": aid, "max_jitter": max(deltas, default=0.0), "unstable": max(deltas, default=0.0) > 1.0,
            "missing": missing, "mixed_factors": len(sizes) > 1}


def replacement_manifest(archive, dest, only_approved=True):
    """Manifesto genérico de substituição. NÃO é um .trsmod e o motor ainda não o consome."""
    entries = []
    for fid in sorted(archive.hd):
        usable = [v for v in archive.hd[fid] if not only_approved or v["state"] == "aprovado"]
        if not usable:
            continue
        v = usable[-1]
        f = archive.frame(fid)
        entries.append({"id": fid, "original_sha256": f["image"], "replacement_sha256": v["image"],
                        "file": f"imagens/{v['image']}.png", "factor": v["factor"], "anchor": v["anchor"],
                        "version": v["version"], "state": v["state"]})
    dest = new_file(dest)
    from .export import write_zip
    doc = {"format": "rainbow-replacement", "version": 1, "runtime_compatible": False,
           "only_approved": only_approved, "entries": entries}
    files = {e["replacement_sha256"] for e in entries}
    items = [("substituicao.json", (json.dumps(doc, ensure_ascii=False, indent=1) + "\n").encode())]
    items += [(f"imagens/{s}.png", archive.image_path(s).read_bytes()) for s in sorted(files)]
    write_zip(dest, items)
    return len(entries)
