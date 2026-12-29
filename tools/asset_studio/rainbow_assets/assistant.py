"""Assistente (M06-M09). Dois provedores, ambos locais:

  filtros  — algoritmos determinísticos (NÃO são IA);
  comfyui  — um ComfyUI em 127.0.0.1 com um fluxo exportado pelo próprio usuário (formato API).

Todo resultado é um CANDIDATO salvo ao lado do documento. Nada substitui a arte sem o usuário aplicar.
"""
import colorsys
import importlib.util
import io
import json
import shutil
import subprocess
import time
import urllib.parse
import urllib.request
import uuid
from dataclasses import asdict, dataclass
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageFilter

from . import production as prod
from .editor import CLEAR, Document, Timeline

MODES = ("refinamento", "detalhes", "iluminacao", "sombras", "contornos", "preencher", "artefatos",
         "paleta", "consistencia", "alternativa")
LOCAL_MODES = ("refinamento", "iluminacao", "sombras", "contornos", "preencher", "artefatos", "paleta")


@dataclass
class Params:
    intensity: float = 0.5          # quanto do resultado entra (ComfyUI: denoise)
    keep_silhouette: bool = True
    keep_palette: bool = True
    detail: float = 0.5
    max_colors: int = 0             # 0 = sem limite
    hard_alpha: bool = True
    seed: int = 0
    prompt: str = ""


def detect(url="http://127.0.0.1:8188"):
    """O que existe nesta máquina. Só observa; não instala nem baixa nada."""
    info = {name: importlib.util.find_spec(mod) is not None
            for name, mod in (("pillow", "PIL"), ("opencv", "cv2"), ("torch", "torch"))}
    info["gpu"] = []
    if shutil.which("lspci"):
        r = subprocess.run(["lspci"], capture_output=True, text=True)
        info["gpu"] = [l.split(": ", 1)[-1] for l in r.stdout.splitlines() if "VGA" in l or "Display" in l]
    try:
        stats = Comfy(url).get("/system_stats", timeout=2)
        info["comfyui"] = {"url": url, "devices": [d.get("name") for d in stats.get("devices", [])]}
    except (OSError, ValueError):
        info["comfyui"] = None
    return info


class Comfy:
    """API local do ComfyUI. Só endereços desta máquina: nada sai para a internet."""

    def __init__(self, url="http://127.0.0.1:8188"):
        host = urllib.parse.urlsplit(url).hostname
        if host not in ("127.0.0.1", "localhost", "::1"):
            raise ValueError("só ComfyUI local (127.0.0.1); serviços externos não são usados")
        self.url = url.rstrip("/")
        self.opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

    def _open(self, path, data=None, headers=None, timeout=60):
        req = urllib.request.Request(self.url + path, data=data, headers=headers or {})
        with self.opener.open(req, timeout=timeout) as r:
            return r.read()

    def get(self, path, timeout=60):
        return json.loads(self._open(path, timeout=timeout))

    def upload(self, name, image):
        b = io.BytesIO()
        image.save(b, "PNG")
        mark = uuid.uuid4().hex
        body = (f'--{mark}\r\nContent-Disposition: form-data; name="image"; filename="{name}"\r\n'
                "Content-Type: image/png\r\n\r\n").encode() + b.getvalue() + f"\r\n--{mark}--\r\n".encode()
        out = json.loads(self._open("/upload/image", body, {"Content-Type": f"multipart/form-data; boundary={mark}"}))
        return out["name"]

    def run(self, workflow, values, timeout=900):
        """Troca os marcadores {{entrada}} {{mascara}} {{prompt}} {{seed}} {{denoise}} e devolve as imagens."""
        def fill(node):
            if isinstance(node, dict):
                return {k: fill(v) for k, v in node.items()}
            if isinstance(node, list):
                return [fill(v) for v in node]
            if isinstance(node, str) and node.startswith("{{") and node.endswith("}}"):
                return values[node[2:-2]]
            return node
        body = json.dumps({"prompt": fill(workflow), "client_id": uuid.uuid4().hex}).encode()
        pid = json.loads(self._open("/prompt", body, {"Content-Type": "application/json"}))["prompt_id"]
        limit = time.monotonic() + timeout
        while time.monotonic() < limit:
            done = self.get(f"/history/{pid}").get(pid)
            if done:
                images = []
                for out in done.get("outputs", {}).values():
                    for i in out.get("images", []):
                        q = urllib.parse.urlencode({k: i.get(k, "") for k in ("filename", "subfolder", "type")})
                        with Image.open(io.BytesIO(self._open(f"/view?{q}"))) as im:
                            images.append(im.convert("RGBA"))
                if not images:
                    raise RuntimeError("o fluxo do ComfyUI terminou sem imagem")
                return images
            time.sleep(0.5)
        raise TimeoutError("o ComfyUI não terminou no tempo limite")


# filtros locais ---------------------------------------------------------------
def _neighbours(px, x, y, w, h):
    return [px[i, j] for i, j in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= i < w and 0 <= j < h]


def clean_orphans(im):
    """Pixel sem nenhum vizinho igual vira a cor vizinha dominante."""
    out, src, dst = im.copy(), im.load(), None
    dst = out.load()
    for y in range(im.height):
        for x in range(im.width):
            n = _neighbours(src, x, y, *im.size)
            if n and src[x, y] not in n:
                best = max(set(n), key=n.count)
                if n.count(best) >= 3:
                    dst[x, y] = best
    return out


def outline(im, color=None):
    """Contorno de 1 pixel, por dentro da silhueta, com a cor mais escura da própria imagem."""
    colors = [c for _, c in im.getcolors(1 << 20) if c[3]]
    if not colors:
        return im.copy()
    color = color or min(colors, key=lambda c: c[0] * 3 + c[1] * 6 + c[2])
    alpha = im.getchannel("A").point(lambda a: 255 if a else 0)
    edge = ImageChops.subtract(alpha, alpha.filter(ImageFilter.MinFilter(3)))
    out = im.copy()
    out.paste(color, (0, 0), edge)
    return out


def shade(im, sign, detail):
    """Faixa de luz (sign=1, vinda do alto-esquerda) ou de sombra (sign=-1, embaixo-direita)."""
    width = 1 + round(detail * 2)
    alpha = im.getchannel("A").point(lambda a: 255 if a else 0)
    moved = Image.new("L", im.size)
    moved.paste(alpha, (sign * width, sign * width))
    band = ImageChops.subtract(alpha, moved)
    out, src, mask = im.copy(), im.load(), band.load()
    dst = out.load()
    factor = 1.3 if sign > 0 else 0.7
    for y in range(im.height):
        for x in range(im.width):
            if mask[x, y] and src[x, y][3]:
                r, g, b, a = src[x, y]
                h, l, s = colorsys.rgb_to_hls(r / 255, g / 255, b / 255)
                rgb = colorsys.hls_to_rgb(h, min(1.0, l * factor), s)
                dst[x, y] = tuple(round(v * 255) for v in rgb) + (a,)
    return out


def smooth_edges(im):
    """Scale2x/EPX: arredonda degraus sem criar cores, mantendo o tamanho (amplia 2x e reduz pelo canto)."""
    w, h = im.size
    src, big = im.load(), Image.new("RGBA", (w * 2, h * 2))
    dst = big.load()
    for y in range(h):
        for x in range(w):
            p = src[x, y]
            a, d = src[x, max(y - 1, 0)], src[x, min(y + 1, h - 1)]
            c, b = src[max(x - 1, 0), y], src[min(x + 1, w - 1), y]
            dst[2 * x, 2 * y] = c if c == a and c != d and a != b else p
            dst[2 * x + 1, 2 * y] = b if a == b and a != c and b != d else p
            dst[2 * x, 2 * y + 1] = c if d == c and d != b and c != a else p
            dst[2 * x + 1, 2 * y + 1] = b if b == d and b != a and d != c else p
    return big.resize((w, h), Image.Resampling.NEAREST)


def fill_region(im, region):
    """Preenche os transparentes DENTRO da região com a cor vizinha, de fora para dentro."""
    out = im.copy()
    px, m = out.load(), region.load()
    todo = [(x, y) for y in range(im.height) for x in range(im.width) if m[x, y] and not px[x, y][3]]
    while todo:
        step = {}
        for x, y in todo:
            n = [c for c in _neighbours(px, x, y, *im.size) if c[3]]
            if n:
                step[x, y] = max(set(n), key=n.count)
        if not step:
            break
        for p, c in step.items():
            px[p] = c
        todo = [p for p in todo if p not in step]
    return out


def to_palette(im, palette):
    """Cada cor vira a mais próxima da paleta; o alfa não muda."""
    colors = [tuple(c[:3]) for c in palette]
    if not colors:
        return im.copy()
    cache, out = {}, im.copy()
    px = out.load()
    for y in range(out.height):
        for x in range(out.width):
            r, g, b, a = px[x, y]
            if a:
                key = (r, g, b)
                if key not in cache:
                    cache[key] = min(colors, key=lambda c: 3 * (c[0] - r) ** 2 + 6 * (c[1] - g) ** 2 + (c[2] - b) ** 2)
                px[x, y] = cache[key] + (a,)
    return out


def limit_colors(im, n):
    colors = sorted(((count, c) for count, c in im.getcolors(1 << 20) if c[3]), reverse=True)
    return to_palette(im, [c for _, c in colors[:n]]) if len(colors) > n else im.copy()


def local_filter(im, mode, p, palette, region=None):
    if mode == "artefatos":
        return clean_orphans(im)
    if mode == "contornos":
        return outline(im)
    if mode == "iluminacao":
        return shade(im, 1, p.detail)
    if mode == "sombras":
        return shade(im, -1, p.detail)
    if mode == "refinamento":
        return smooth_edges(clean_orphans(im))
    if mode == "preencher":
        if region is None:
            raise ValueError("selecione a região a preencher")
        return fill_region(im, region)
    if mode == "paleta":
        return to_palette(im, palette)
    raise ValueError(f"o modo '{mode}' precisa do ComfyUI local")


def constrain(base, out, p, palette, locked=None, region=None):
    """Impõe os controles artísticos ao resultado, venha de onde vier."""
    out = out.convert("RGBA")
    if out.size != base.size:
        out = out.resize(base.size, Image.Resampling.NEAREST)
    if p.hard_alpha:
        out.putalpha(out.getchannel("A").point(lambda a: 255 if a >= 128 else 0))
    if p.keep_silhouette and region is None:
        alpha = base.getchannel("A")
        out = fill_region(out, alpha.point(lambda a: 255 if a else 0))
        out.putalpha(alpha)
    if p.keep_palette:
        out = to_palette(out, palette)
    if p.max_colors:
        out = limit_colors(out, p.max_colors)
    keep = Image.new("L", base.size)                          # onde o candidato pode mexer
    keep.paste(255, (0, 0, *base.size))
    if region is not None:
        keep = region.copy()
    if locked is not None:
        keep = ImageChops.multiply(keep, ImageChops.invert(locked))
    result = base.copy()
    result.paste(out, (0, 0), keep)
    return result


# candidatos -------------------------------------------------------------------
def lock_region(doc, rect=None, clear=False):
    """Bloqueia um retângulo (células) contra qualquer candidato. Fica gravado com o documento."""
    path = doc.dir / "travas.png"
    if clear:
        path.unlink(missing_ok=True)
        return None
    doc.dir.mkdir(parents=True, exist_ok=True)
    mask = locked_mask(doc) or Image.new("L", doc.size)
    ImageDraw.Draw(mask).rectangle(rect, fill=255)
    mask.save(path)
    return mask


def locked_mask(doc):
    path = doc.dir / "travas.png"
    if not path.is_file():
        return None
    with Image.open(path) as im:
        return im.convert("L")


def candidates(doc):
    out = []
    for f in sorted((doc.dir / "candidatos").glob("*.json")):
        out.append(json.loads(f.read_text(encoding="utf-8")))
    return out


def _store(doc, image, provider, mode, params):
    folder = doc.dir / "candidatos"
    folder.mkdir(parents=True, exist_ok=True)
    cid = f"{time.time_ns():x}"
    image.save(folder / f"{cid}.png")
    (folder / f"{cid}.json").write_text(json.dumps(
        {"id": cid, "provider": provider, "mode": mode, "params": asdict(params), "when": prod.now()},
        ensure_ascii=False, indent=1), encoding="utf-8")
    prod.log(doc.archive.root, "candidato", resource=prod.resource_id(doc.archive, doc.frame_id), scale=doc.scale)
    return cid


def candidate_image(doc, cid):
    with Image.open(doc.dir / "candidatos" / f"{Path(cid).name}.png") as im:
        return im.convert("RGBA")


def generate(doc, mode, params=None, provider="filtros", count=1, workflow=None, comfy=None):
    """Cria candidatos a partir do estado atual do documento. A arte do documento não muda."""
    if mode not in MODES:
        raise ValueError("modo desconhecido")
    p = params or Params()
    doc.save()
    base, locked, region = doc.flatten(), locked_mask(doc), doc.selection
    ids = []
    for n in range(count):
        q = Params(**{**asdict(p), "seed": p.seed + n})
        if provider == "filtros":
            raw = [local_filter(base, mode, q, doc.palette, region)]
            if q.intensity < 1 and mode not in ("preencher", "paleta"):
                raw = [Image.blend(base, raw[0], max(0.0, q.intensity))]
        elif provider == "comfyui":
            if not workflow or comfy is None:
                raise ValueError("o ComfyUI precisa de um fluxo exportado em formato API")
            graph = json.loads(Path(workflow).read_text(encoding="utf-8"))
            mask = (region or Image.new("L", doc.size, 255))
            if locked is not None:
                mask = ImageChops.multiply(mask, ImageChops.invert(locked))
            flat = Image.new("RGBA", doc.size, (255, 0, 255, 255))
            flat.alpha_composite(base)
            raw = comfy.run(graph, {"entrada": comfy.upload("rs_entrada.png", flat),
                                    "mascara": comfy.upload("rs_mascara.png", mask),
                                    "prompt": q.prompt or mode, "seed": q.seed, "denoise": q.intensity})
        else:
            raise ValueError("provedor desconhecido")
        for image in raw:
            ids.append(_store(doc, constrain(base, image, q, doc.palette, locked, region), provider, mode, q))
    return ids


def apply_candidate(doc, cid, over_approved=False):
    """Vira camada nova no documento (desfazer volta). Arte aprovada só é trocada com confirmação."""
    if doc.state == "aprovado" and not over_approved:
        raise PermissionError("este recurso já está aprovado; confirme para substituir")
    info = next(c for c in candidates(doc) if c["id"] == cid)
    image = candidate_image(doc, cid)

    def change():
        doc.layers = [{**l, "visible": False} for l in doc.layers] + \
            [{"name": f"candidato {info['mode']}", "visible": True, "opacity": 1.0, "image": image}]
        doc.active = len(doc.layers) - 1
        doc.method = "ia" if info["provider"] == "comfyui" else "filtro"
        doc.state = "gerado_ia" if info["provider"] == "comfyui" else "rascunho"
    doc.commit(change)


def discard_candidate(doc, cid):
    stem = doc.dir / "candidatos" / Path(cid).name
    stem.with_suffix(".png").unlink(missing_ok=True)
    stem.with_suffix(".json").unlink(missing_ok=True)
    prod.log(doc.archive.root, "rejeitado", resource=prod.resource_id(doc.archive, doc.frame_id), scale=doc.scale)


# consistência de animação ------------------------------------------------------
def review_animation(archive, key, scale):
    """Por quadro: silhueta comparada à referência, cores fora da paleta comum e oscilação entre vizinhos."""
    line = Timeline(archive, key, scale)
    docs = [line.document(i) for i in range(len(line.steps))]
    palette = {tuple(c) for d in docs for c in (x for _, x in d.reference.getcolors(1 << 20)) if c[3]}
    drift = []
    rows = []
    for i, d in enumerate(docs):
        im = d.flatten()
        a = im.getchannel("A").point(lambda v: 255 if v >= 128 else 0)
        b = d.reference.getchannel("A").point(lambda v: 255 if v >= 128 else 0)
        inter, union = ImageChops.darker(a, b).histogram()[255], ImageChops.lighter(a, b).histogram()[255]
        box, ref = a.getbbox(), b.getbbox()
        move = None
        if box and ref:
            move = ((box[0] + box[2] - ref[0] - ref[2]) / 2 / scale, (box[3] - ref[3]) / scale)
        drift.append(move)
        rows.append({"frame": d.frame_id, "silhouette_iou": round(inter / union, 4) if union else 1.0,
                     "new_colors": sum(1 for _, c in im.getcolors(1 << 20) if c[3] and c not in palette)})
    pairs = list(zip(drift, drift[1:] + drift[:1]))
    jitter = max((max(abs(q[0] - p[0]), abs(q[1] - p[1])) for p, q in pairs if p and q), default=0.0)
    return {"frames": rows, "max_jitter": round(jitter, 3), "unstable": jitter > 1.0}


def propagate_palette(archive, key, scale, source_index):
    """Leva as cores de um quadro aos demais da animação (cor mais próxima). Pula aprovados."""
    line = Timeline(archive, key, scale)
    source = line.document(source_index).flatten()
    palette = [c for _, c in source.getcolors(1 << 20) if c[3]]
    changed = skipped = 0
    seen = set()
    for i in range(len(line.steps)):
        d = line.document(i)
        if i == source_index or d.cell in seen or d.cell == line.document(source_index).cell:
            continue
        seen.add(d.cell)
        if d.state == "aprovado":
            skipped += 1
            continue
        locked = locked_mask(d)
        base = d.flatten()
        new = constrain(base, to_palette(base, palette), Params(keep_palette=False), palette, locked)
        if new.tobytes() != base.tobytes():
            d.replace(new, "paleta propagada")
            changed += 1
    return {"changed": changed, "skipped_approved": skipped}


__all__ = ["Comfy", "Params", "detect", "generate", "apply_candidate", "discard_candidate", "candidates",
           "candidate_image", "lock_region", "locked_mask", "review_animation", "propagate_palette", "MODES",
           "LOCAL_MODES", "CLEAR", "Document"]
