import csv
import json
import shutil
import subprocess
import threading
import zipfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from io import BytesIO
from pathlib import Path

import pytest
from PIL import Image

from rainbow_assets import assistant as ai, editor as ed, package, production as prod

STUDIO = Path(__file__).resolve().parents[1]
MOTOR = STUDIO.parents[1] / "motor"

def board(a):
    return prod.Board(a)


def paint(a, fid, scale, color=(200, 30, 90, 255), state=None):
    d = ed.Document(a, fid, scale)
    x, y = next((x, y) for y in range(d.size[1]) for x in range(d.size[0]) if d.reference.getpixel((x, y))[3])
    d.stroke([(x, y)], color)
    if state:
        d.set_state(state)
    return d


def frames(a):
    return sorted(a.frames)


@pytest.fixture
def first(archive):
    return "demo:concha:f0000"


def test_totals_count_duplicates_once(archive):
    b = board(archive)
    t = b.totals()
    unique = {archive.images[f["image"]]["pixel_sha256"] for f in archive.frames.values()}
    assert t["recursos_identificados"] == len(archive.frames)
    assert t["quadros_unicos"] == len(unique) < len(archive.frames)
    assert t["elegiveis"] == len(unique) > 0
    assert t["entidades"] == 3 and t["animacoes"] == 4
    assert t["classificados"] + t["nao_classificados"] == len(unique)


def test_opening_is_not_work_and_duplicates_share(archive):
    groups = archive.duplicates()
    assert groups
    a, b = groups[0][:2]
    ed.Document(archive, a, 2).save()
    assert board(archive).progress(scale=2)[2]["alternativas"] == 0
    paint(archive, b, 2, state="aprovado")
    bd = board(archive)
    assert bd.of[a] == bd.of[b]
    assert bd.progress(scale=2)[2]["aprovados"] == 1
    assert ed.Document(archive, a, 2).state == "aprovado"


def test_scales_are_independent_and_states_move(archive, first):
    bd = board(archive)
    rid, total = bd.of[first], len(bd.eligible)
    paint(archive, first, 2)
    assert board(archive).state(rid, 2) == "em_edicao"
    ed.Document(archive, first, 2).set_state("em_revisao")
    assert board(archive).state(rid, 2) == "aguardando_revisao"
    ed.Document(archive, first, 2).set_state("aprovado")
    p = board(archive).progress()
    assert p[2]["aprovados"] == 1 and p[4]["aprovados"] == 0 and p[8]["aprovados"] == 0
    assert p[4]["estados"]["nao_iniciado"] == total
    assert p[2]["producao_pct"] == prod.percent(1, total) and p[4]["producao_pct"] == 0
    ed.Document(archive, first, 2).set_state("rejeitado")
    assert board(archive).progress()[2]["aprovados"] == 0
    kinds = [e["kind"] for e in prod.Ledger(archive.root).data["events"]]
    assert kinds == ["em_revisao", "aprovado", "rejeitado"]


def test_percent_never_rounds_up_to_100():
    assert prod.percent(9999, 10000) == 99.9
    assert prod.percent(3, 3) == 100.0
    assert prod.percent(0, 0) is None


def test_receipts_need_approved_exact_image(archive, first):
    rid = board(archive).of[first]
    with pytest.raises(ValueError):
        prod.add_receipt(archive, rid, 4, "0" * 64, "carregador", True)
    paint(archive, first, 4, state="aprovado")
    sha = board(archive).status[rid, 4]["image"]
    with pytest.raises(ValueError):                                  # negativo: outra imagem
        prod.add_receipt(archive, rid, 4, "0" * 64, "carregador", True)
    prod.add_receipt(archive, rid, 4, sha, "carregador", False, "falhou")
    assert board(archive).state(rid, 4) == "erro" and board(archive).errors()[0]["detail"] == "falhou"
    prod.add_receipt(archive, rid, 4, sha, "carregador", True)
    p = board(archive).progress(scale=4)[4]
    assert board(archive).state(rid, 4) == "testado" and p["testados"] == 1 and p["integrados"] == 0
    prod.add_receipt(archive, rid, 4, sha, "jogo", True)
    assert board(archive).progress(scale=4)[4]["integrados"] == 1
    paint(archive, first, 4, color=(1, 250, 2, 255))                 # arte mudou: recibos não valem
    assert board(archive).state(rid, 4) == "aguardando_revisao"


def test_delete_alternative(archive, first):
    rid = board(archive).of[first]
    paint(archive, first, 8, state="aprovado")
    assert prod.delete_alternative(archive, first, 8)
    assert board(archive).state(rid, 8) == "nao_iniciado"
    assert list((archive.root / "producao" / "lixeira").iterdir())
    assert not prod.delete_alternative(archive, first, 8)


def test_revision_changes_on_every_action(archive, first):
    seen = [prod.revision(archive.root)]
    paint(archive, first, 2)
    seen.append(prod.revision(archive.root))
    ed.Document(archive, first, 2).set_state("aprovado")
    seen.append(prod.revision(archive.root))
    prod.delete_alternative(archive, first, 2)
    seen.append(prod.revision(archive.root))
    archive.save()
    seen.append(prod.revision(archive.root))
    assert len(set(seen)) == len(seen)


def test_filters_hierarchy_history_report(archive, first, tmp_path):
    paint(archive, first, 4, state="aprovado")
    b = board(archive)
    rid = b.of[first]
    day = b.status[rid, 4]["modified"][:10]
    assert b.select(state="aprovado", scale=4) == [rid]
    assert b.select(state="aprovado", scale=2) == []
    assert b.select(method="manual", since=day, until=day) == [rid]
    assert b.select(since="2999-01-01") == []
    assert rid in b.select(category="01_Personagens", state="aprovado")
    assert rid not in b.select(category="08_Magias")
    assert sum(map(len, b.groups("categoria").values())) == len(b.eligible)
    walk = "demo:concha:caminhada"
    missing = {r["animation"]: r for r in b.incomplete_animations(4)}
    assert walk in missing and first not in missing[walk]["missing"]
    b.record_today()
    out = prod.export_history(archive, tmp_path / "h.json")
    days = json.loads(out.read_text())["days"]
    assert days[day]["escalas"]["4"]["aprovados"] == 1 and days[day]["escalas"]["2"]["aprovados"] == 0
    rows = list(csv.DictReader(prod.export_history(archive, tmp_path / "h.csv").open()))
    assert [r["aprovados"] for r in rows] == ["0", "1", "0"]
    text = prod.report(archive)
    assert "Animações incompletas em X4" in text and "desconhecido" in text


@pytest.fixture(scope="module")
def probe(tmp_path_factory):
    if not (MOTOR / "src" / "ct_alt.c").is_file() or not shutil.which("gcc"):
        pytest.skip("sem a pasta motor/ ou sem gcc: carregador C não testado")
    out = tmp_path_factory.mktemp("sonda") / "ct_alt_probe"
    src = [MOTOR / "tests" / "ct_alt_probe.c"] + [MOTOR / "src" / n for n in
                                                  ("ct_alt.c", "sprite_png.c", "assets.c", "lz.c", "romview.c")]
    subprocess.run(["gcc", "-O1", "-g", "-std=gnu11", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-I", str(MOTOR / "src"), *map(str, src), "-o", str(out)], check=True)
    return out


def test_package_and_loader(archive, first, tmp_path, probe):
    for k in (2, 4, 8):
        paint(archive, first, k, state="aprovado")
    other = next(f for f in frames(archive) if f.startswith("demo:grama"))
    ed.Document(archive, other, 4).set_state("aprovado")              # só ampliação: cópia, tem de ser recusada
    r = package.build(archive, tmp_path / "a.trsmod", "arte_a", "Arte A")
    assert r["included"] == 3 and len(r["refused"]) == 1 and r["scales"] == [2, 4, 8]
    with zipfile.ZipFile(tmp_path / "a.trsmod") as z:
        z.extractall(tmp_path / "a")
        assert not [n for n in z.namelist() if n.endswith((".sfc", ".srm", ".dat"))]
    t = package.test_in_loader(archive, "arte_a", probe)
    assert (t["passed"], t["failed"]) == (3, 0), t
    b = board(archive)
    assert b.progress()[8]["testados"] == 1 and b.progress()[8]["integrados"] == 0
    assert b.select(package="arte_a") == [b.of[first]]
    checker = STUDIO.parents[1] / "tools" / "trsmod.py"
    if checker.is_file():
        c = subprocess.run(["python3", "-I", str(checker), "conferir", str(tmp_path / "a.trsmod")],
                           capture_output=True, text=True)
        assert c.returncode == 0 and "PACOTE OK" in c.stdout, c.stdout

    mod = tmp_path / "a" / "arte_a"
    rid = b.of[first]
    size = archive.images[archive.frames[first]["image"]]

    def ask(*dirs, scale=8):
        return subprocess.run([str(probe), "4", *map(str, dirs)], input=f"{rid} {scale}\n", capture_output=True,
                              text=True, check=True).stdout.splitlines()
    screen = f"tela {size['width'] * 4}x{size['height'] * 4} "
    assert screen in ask(mod)[1] and screen in ask(mod, scale=2)[1]   # X8 e X2 ocupam o mesmo tamanho na tela
    assert ask(mod, scale=1)[1].endswith("original")
    twin = tmp_path / "gemeo"
    shutil.copytree(mod, twin)
    out = ask(mod, twin)
    assert out[0].endswith("conflitos 3") and out[1].endswith("original")
    (mod / "alt" / f"x8_{rid.replace('-', '_')}.png").write_bytes(b"estragado")
    out = ask(mod)
    assert "recusados 1" in out[0] and out[1].endswith("original")


def test_assistant_candidates_never_replace_alone(archive, first):
    d = paint(archive, first, 4, state="aprovado")
    before = d.flatten().tobytes()
    ids = ai.generate(d, "sombras", ai.Params(intensity=1, keep_palette=False), count=2)
    assert len(ids) == 2 and ed.Document(archive, first, 4).flatten().tobytes() == before
    cand = ai.candidate_image(d, ids[0])
    assert cand.tobytes() != before
    assert cand.getchannel("A").tobytes() == d.flatten().getchannel("A").tobytes()
    with pytest.raises(PermissionError):
        ai.apply_candidate(d, ids[0])
    ai.apply_candidate(d, ids[0], over_approved=True)
    assert d.state == "rascunho" and d.method == "filtro"
    d.undo()
    assert d.state == "aprovado" and d.flatten().tobytes() == before


def test_locked_region_and_palette(archive, first):
    d = ed.Document(archive, first, 4)
    base = d.flatten()
    ai.lock_region(d, (0, 0, d.size[0] - 1, d.size[1] // 2))
    cid = ai.generate(d, "sombras", ai.Params(intensity=1, keep_palette=False))[0]
    cand = ai.candidate_image(d, cid)
    half = (0, 0, d.size[0], d.size[1] // 2 + 1)
    assert cand.crop(half).tobytes() == base.crop(half).tobytes() and cand.tobytes() != base.tobytes()
    cid = ai.generate(d, "iluminacao", ai.Params(intensity=1))[0]
    colors = {c for _, c in ai.candidate_image(d, cid).getcolors(1 << 16)}
    assert colors <= {c for _, c in base.getcolors(1 << 16)}


def test_filter_candidate_is_not_counted_as_ai(archive, first):
    d = ed.Document(archive, first, 2)
    ai.generate(d, "contornos", ai.Params(intensity=1, keep_palette=False))
    assert board(archive).state(board(archive).of[first], 2) == "nao_iniciado"


def test_modes_without_ai_refuse(archive, first):
    d = ed.Document(archive, first, 2)
    with pytest.raises(ValueError):
        ai.generate(d, "detalhes")
    with pytest.raises(ValueError):
        ai.Comfy("http://example.com:8188")


def test_comfyui_protocol_with_fake_local_server(archive, first, tmp_path):
    seen = {}

    class Fake(BaseHTTPRequestHandler):
        def log_message(self, *a):
            pass

        def send(self, data):
            self.send_response(200)
            self.end_headers()
            self.wfile.write(data)

        def do_POST(self):
            body = self.rfile.read(int(self.headers["Content-Length"]))
            if self.path == "/prompt":
                seen["graph"] = json.loads(body)["prompt"]
                return self.send(b'{"prompt_id": "p1"}')
            self.send(b'{"name": "enviada.png"}')

        def do_GET(self):
            if self.path.startswith("/history/"):
                return self.send(json.dumps({"p1": {"outputs": {"9": {"images": [{"filename": "s.png"}]}}}}).encode())
            b = BytesIO()
            Image.new("RGBA", (16, 16), (255, 0, 0, 255)).save(b, "PNG")
            self.send(b.getvalue())

    server = ThreadingHTTPServer(("127.0.0.1", 0), Fake)
    threading.Thread(target=server.serve_forever, daemon=True).start()
    try:
        flow = tmp_path / "fluxo.json"
        flow.write_text(json.dumps({"1": {"inputs": {"image": "{{entrada}}", "denoise": "{{denoise}}"}}}))
        d = ed.Document(archive, first, 2)
        cid = ai.generate(d, "detalhes", ai.Params(intensity=0.4), "comfyui", workflow=flow,
                          comfy=ai.Comfy(f"http://127.0.0.1:{server.server_port}"))[0]
    finally:
        server.shutdown()
    assert seen["graph"]["1"]["inputs"] == {"image": "enviada.png", "denoise": 0.4}
    assert ai.candidate_image(d, cid).size == d.size
    assert board(archive).state(board(archive).of[first], 2) == "gerado_ia"      # pendente conta como IA
    ai.apply_candidate(d, cid)
    assert board(archive).status[board(archive).of[first], 2]["method"] == "ia"


def test_animation_review_and_palette_propagation(archive):
    key = "demo:concha:caminhada"
    clean = ai.review_animation(archive, key, 2)
    assert all(r["silhouette_iou"] == 1 and r["new_colors"] == 0 for r in clean["frames"])
    assert not clean["unstable"]
    line = ed.Timeline(archive, key, 2)
    d = line.document(1)
    d.move(12, 0)
    assert ai.review_animation(archive, key, 2)["unstable"]
    assert ai.propagate_palette(archive, key, 2, 0)["skipped_approved"] == 0


def test_discovery_identity_and_search(archive, source, tmp_path):
    from rainbow_assets import discovery
    from rainbow_assets.model import Archive
    with pytest.raises(PermissionError):
        discovery.discover(archive, source)
    empty = Archive(tmp_path / "novo")
    r = discovery.discover(empty, source.parent, authorized=True)
    assert r["recursos_novos"] == len(board(archive).resources) and not r["erros"]
    paint(empty, "demo:concha:f0000", 2, state="aprovado")
    again = discovery.discover(empty, source.parent, authorized=True)
    assert again["recursos_novos"] == 0 and board(empty).progress()[2]["aprovados"] == 1   # trabalho preservado
    package.build(empty, tmp_path / "mods" / "m.trsmod", "m", "M")
    found = discovery.discover(empty, tmp_path / "mods", authorized=True)["alternativas_existentes"]
    assert list(found.values()) == [["m.trsmod: X2"]]
    assert discovery.identity_manifest(empty, tmp_path / "id.json") == len(board(empty).resources)
    rows = json.loads((tmp_path / "id.json").read_text())["resources"]
    assert any(x["alternatives"].get("x2", {}).get("state") == "aprovado" and x["animations"] for x in rows)
    b = board(archive)
    assert b.select(text="Brilho") and b.select(text="não existe") == []
    assert b.select(text=b.eligible[0]) == [b.eligible[0]]
