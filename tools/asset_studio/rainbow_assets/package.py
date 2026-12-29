"""Pacote .trsmod de arte alternativa (M04/M05/M10) e o teste dele no carregador em C do motor."""
import io
import json
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

from PIL import Image

from . import production as prod
from .editor import Document, upscale
from .safety import git_root, new_file, sha256_bytes

MOD_ID = re.compile(r"^[a-z0-9_]{1,40}$")


def art_of(archive, rid, scale, status):
    """Imagem RGBA aprovada daquele recurso/escala e o quadro a que pertence."""
    fid = status["frame"]
    if status["source"] == "editor":
        return Document(archive, fid, scale).flatten(), fid
    return archive.open_image(status["image"]), fid


def to_indexed(im):
    """PNG indexado com o índice 0 transparente. Recusa transparência parcial e mais de 255 cores."""
    im = im.convert("RGBA")
    if any(0 < v < 255 for v, n in enumerate(im.getchannel("A").histogram()) if n):
        raise ValueError("transparência parcial não é aceita pelo carregador v1")
    colors = [c for _, c in im.getcolors(1 << 20) if c[3] == 255]
    if len(colors) > 255:
        raise ValueError(f"cores demais para o carregador v1: {len(colors)} (máximo 255)")
    table = {c: i + 1 for i, c in enumerate(sorted(colors))}
    out = Image.new("P", im.size, 0)
    out.putdata([table.get(p, 0) for p in im.get_flattened_data()]
                if hasattr(im, "get_flattened_data") else [table.get(p, 0) for p in im.getdata()])
    out.putpalette([0, 0, 0] + [v for c in sorted(colors) for v in c[:3]])
    b = io.BytesIO()
    out.save(b, "PNG", transparency=0)
    return b.getvalue()


def build(archive, dest, mod_id, name, scales=prod.SCALES, only=None):
    """Só arte APROVADA entra. Devolve {incluidos, recusados}. `only` limita a alguns recursos."""
    if not MOD_ID.match(mod_id):
        raise ValueError("id do mod: só a-z, 0-9 e _")
    if git_root(Path(dest).parent):
        raise ValueError("o pacote não pode ser criado dentro de um repositório git")
    board = prod.Board(archive)
    wanted = set(board.eligible if only is None else only)
    files, lines, entries, refused, used = {}, ["CTALT1"], {}, [], set()
    for (rid, scale), st in sorted(board.status.items()):
        if rid not in wanted or scale not in scales or st["state"] not in prod.DONE:
            continue
        im, fid = art_of(archive, rid, scale, st)
        ref = archive.open_image(archive.frame(fid)["image"])
        lw, lh = ref.size
        try:
            if im.size != (lw * scale, lh * scale):
                raise ValueError("tamanho não corresponde ao recurso lógico")
            if im.tobytes() == upscale(ref, scale).tobytes():
                raise ValueError("é só a ampliação do original (seria cópia do jogo), não é arte alternativa")
            raw = to_indexed(im)
        except ValueError as e:
            refused.append({"resource": rid, "scale": scale, "reason": str(e)})
            continue
        anchor = archive.frame(fid)["anchor"] or [0, 0]
        fname = f"x{scale}_{rid.replace('-', '_')}.png"
        files[fname] = raw
        lines.append("\t".join(map(str, (rid, scale, lw, lh, anchor[0], anchor[1], fname, sha256_bytes(raw)))))
        e = entries.setdefault(rid, {"id": rid, "logical_size": [lw, lh], "anchor": anchor, "frames":
                                     board.resources[rid], "files": {}})
        e["files"][str(scale)] = {"file": fname, "sha256": sha256_bytes(raw), "source_image": st["image"]}
        used.add(scale)
    if not entries:
        raise ValueError("nada para empacotar: nenhum recurso aprovado passou na validação"
                         + (f" ({refused[0]['reason']})" if refused else ""))
    options = [{"id": "off", "name": "Desligado", "patches": []}]
    options += [{"id": f"x{k}", "name": f"Arte alternativa X{k}", "patches": [], "sprites_alt": "alt", "escala": k}
                for k in sorted(used)]
    mod = {"id": mod_id, "name": name, "description": "Arte alternativa (Rainbow Shell Asset Studio).",
           "options": options}
    contents = {"pacote.json": {"formato": "trsmod/1", "nome": name, "versao": "1", "mods": [mod_id]},
                f"{mod_id}/mod.json": mod,
                f"{mod_id}/alt/indice.json": {"formato": "rainbow-alt/1", "recursos": list(entries.values())}}
    blobs = {k: (json.dumps(v, ensure_ascii=False, indent=1) + "\n").encode() for k, v in contents.items()}
    blobs[f"{mod_id}/alt/indice.txt"] = ("\n".join(lines) + "\n").encode()
    blobs.update({f"{mod_id}/alt/{k}": v for k, v in files.items()})
    dest = new_file(dest)
    with zipfile.ZipFile(dest, "w", zipfile.ZIP_DEFLATED) as z:
        for k in sorted(blobs):
            info = zipfile.ZipInfo(k, date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, blobs[k])
    led = prod.Ledger(archive.root)
    led.data["packages"][mod_id] = {"file": str(dest), "sha256": prod.file_sha(dest), "when": prod.now(),
                                    "resources": sorted(entries), "scales": sorted(used)}
    led.data["events"].append({"when": prod.now(), "kind": "pacote", "package": mod_id, "count": len(entries)})
    led.save()
    return {"included": len(lines) - 1, "resources": len(entries), "refused": refused, "scales": sorted(used)}


def default_motor():
    """A pasta motor/ ao lado, quando o estúdio roda de dentro do ctport."""
    m = Path(__file__).resolve().parents[3] / "motor"
    return m if (m / "src" / "ct_alt.c").is_file() else None


def build_probe(motor, cache=None):
    """Compila a sonda do carregador com o gcc da máquina."""
    motor = Path(motor)
    if not (motor / "src" / "ct_alt.c").is_file():
        raise ValueError("esta pasta motor/ não tem o carregador (branch tools/asset-studio-r03)")
    out = Path(cache or Path.home() / ".cache" / "rainbow-asset-studio") / "ct_alt_probe"
    out.parent.mkdir(parents=True, exist_ok=True)
    src = [motor / "tests" / "ct_alt_probe.c"] + [motor / "src" / n for n in
                                                  ("ct_alt.c", "sprite_png.c", "assets.c", "lz.c", "romview.c")]
    r = subprocess.run(["gcc", "-O2", "-std=gnu11", "-I", str(motor / "src"), *map(str, src), "-o", str(out)],
                       capture_output=True, text=True)
    if r.returncode:
        raise RuntimeError("não compilou a sonda: " + r.stderr[-400:])
    return out


def _fnv(data):
    h = 1469598103934665603
    for byte in data:
        h = ((h ^ byte) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return f"{h:016x}"


def test_in_loader(archive, mod_id, probe, out=4):
    """Roda o carregador C sobre o pacote e compara cada composição com a calculada aqui. Grava os recibos.
    Testa o CARREGADOR/compositor, não o jogo em execução."""
    led = prod.Ledger(archive.root).data
    pkg = led["packages"][mod_id]
    if prod.file_sha(pkg["file"]) != pkg["sha256"]:
        raise ValueError("o arquivo do pacote mudou desde que foi gerado")
    with tempfile.TemporaryDirectory() as tmp:
        with zipfile.ZipFile(pkg["file"]) as z:
            z.extractall(tmp)                                  # pacote gerado por nós e conferido pelo SHA-256
        mod = Path(tmp) / mod_id
        doc = json.loads((mod / "alt" / "indice.json").read_text(encoding="utf-8"))
        asks = [(e, int(k), f) for e in doc["recursos"] for k, f in e["files"].items()]
        r = subprocess.run([str(probe), str(out), str(mod)],
                           input="".join(f"{e['id']} {k}\n" for e, k, _ in asks),
                           capture_output=True, text=True, timeout=600)
        if r.returncode:
            raise RuntimeError(f"a sonda do carregador falhou ({r.returncode}): {r.stderr[-400:]}")
        answers = r.stdout.splitlines()
        if len(answers) != len(asks) + 1:
            raise RuntimeError("resposta incompleta da sonda")
        passed = failed = 0
        for (e, k, f), line in zip(asks, answers[1:]):
            size = (e["logical_size"][0] * out, e["logical_size"][1] * out)
            with Image.open(mod / "alt" / f["file"]) as im:
                shown = im.convert("RGBA").resize(size, Image.Resampling.NEAREST)
            canvas = Image.new("RGBA", size, (0, 0, 0, 255))
            canvas.alpha_composite(shown)
            expected = f"{e['id']} {k} ok tela {size[0]}x{size[1]} "
            ok = line.startswith(expected) and line.endswith(_fnv(canvas.convert("RGB").tobytes()))
            passed, failed = passed + ok, failed + (not ok)
            try:
                prod.add_receipt(archive, e["id"], k, f["source_image"], "carregador", ok,
                                 "" if ok else f"carregador: {line[:160]}")
            except ValueError:                                 # a arte mudou depois do pacote: sem recibo
                pass
    return {"passed": passed, "failed": failed, "header": answers[0]}
