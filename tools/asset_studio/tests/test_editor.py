import io
import json
import zipfile

import pytest
from PIL import Image

from rainbow_assets import editor as ed
from rainbow_assets import export

FRAME = "demo:concha:f0000"
WALK = "demo:concha:caminhada"
RED = (255, 0, 0, 255)


def base(archive, fid=FRAME):
    return archive.open_image(archive.frame(fid)["image"])


@pytest.mark.parametrize("scale", ed.SCALES)
def test_grid_correspondence(archive, scale):
    b = base(archive)
    d = ed.Document(archive, FRAME, scale)
    assert d.size == (b.width * scale, b.height * scale) and d.logical_size == b.size
    flat = d.flatten()
    for x in range(b.width):
        for y in range(b.height):
            block = flat.crop((x * scale, y * scale, (x + 1) * scale, (y + 1) * scale))
            assert block.getcolors() == [(scale * scale, b.getpixel((x, y)))]
    assert d.anchor == [12 * scale, 31 * scale]


@pytest.mark.parametrize("fid", ["demo:grama:f0000", "demo:brilho:f0000"])
def test_any_category_and_size(archive, fid):
    b = base(archive, fid)
    assert ed.Document(archive, fid, 8).size == (b.width * 8, b.height * 8)


def test_scales_are_independent_and_source_untouched(archive):
    original = archive.image_path(archive.frame(FRAME)["image"]).read_bytes()
    for s in ed.SCALES:
        ed.Document(archive, FRAME, s).save()
    before = {s: (ed.cell_dir(archive, FRAME, s) / "imagem.png").read_bytes() for s in (4, 8)}
    ed.Document(archive, FRAME, 2).stroke([(0, 0)], RED)
    assert Image.open(ed.cell_dir(archive, FRAME, 2) / "imagem.png").getpixel((0, 0)) == RED
    for s in (4, 8):
        assert (ed.cell_dir(archive, FRAME, s) / "imagem.png").read_bytes() == before[s]
    assert archive.image_path(archive.frame(FRAME)["image"]).read_bytes() == original


def test_undo_redo_persist_after_reopen(archive):
    d = ed.Document(archive, FRAME, 4)
    start = d.flatten().tobytes()
    d.add_layer()
    d.fill(0, 0, RED)
    painted = d.flatten().tobytes()
    again = ed.Document(archive, FRAME, 4)
    assert again.flatten().tobytes() == painted
    assert again.undo() and again.undo() and not again.undo()
    assert again.flatten().tobytes() == start and len(again.layers) == 1
    assert again.redo() and again.redo()
    assert ed.Document(archive, FRAME, 4).flatten().tobytes() == painted


def test_tools(archive):
    d = ed.Document(archive, FRAME, 2)
    d.add_layer()
    d.stroke([(0, 0), (5, 5)], RED)
    assert all(d.pick(i, i) == RED for i in range(6))
    d.stroke([(2, 2)], ed.CLEAR)
    assert d.layers[1]["image"].getpixel((2, 2))[3] == 0
    d.stroke([(1, 0)], RED, mirror=True)
    assert d.pick(d.size[0] - 2, 0) == RED
    d.select_rect(0, 10, 3, 13)
    d.fill(1, 11, RED)
    assert d.pick(3, 13) == RED and d.layers[1]["image"].getpixel((4, 13))[3] == 0
    d.move(10, 0)
    assert d.layers[1]["image"].getpixel((11, 11)) == RED and d.layers[1]["image"].getpixel((1, 11))[3] == 0
    d.deselect()
    d.select_free([(0, 20), (8, 20), (0, 28)])
    d.paste(d.copy_selection())
    d.deselect()
    d.shape("retangulo", 0, 40, 6, 46, RED)
    d.shape("elipse", 10, 40, 20, 50, RED, True)
    d.flip(True)
    d.set_layer(opacity=0.5)
    assert d.flatten().size == d.size
    d.add_color(RED)
    assert list(RED) in ed.Document(archive, FRAME, 2).palette


@pytest.mark.parametrize("src,dst", [(2, 4), (2, 8), (4, 8), (8, 4), (8, 2), (4, 2)])
def test_transfers_are_explicit_and_reversible(archive, src, dst):
    s = ed.Document(archive, FRAME, src)
    s.select_rect(0, 0, src - 1, src - 1)          # um pixel original inteiro
    s.fill(0, 0, RED)
    d = ed.Document(archive, FRAME, dst)
    d.save()
    before = d.flatten().tobytes()
    preview = ed.transfer_preview(archive, FRAME, src, dst)
    assert ed.Document(archive, FRAME, dst).flatten().tobytes() == before    # prévia não grava
    out = ed.transfer(archive, FRAME, src, dst)
    assert out.flatten().tobytes() == preview.tobytes() and preview.getpixel((0, 0)) == RED
    assert out.undo() and out.flatten().tobytes() == before


def test_restore_and_approval(archive):
    d = ed.Document(archive, FRAME, 4)
    start = d.flatten().tobytes()
    d.stroke([(0, 0)], RED)
    d.set_state("aprovado")
    d.stroke([(1, 1)], RED)
    assert d.state == "em_revisao"
    d.restore_reference()
    assert d.flatten().tobytes() == start
    assert d.undo() and d.flatten().tobytes() != start


def test_timeline_duplicate_duration_light_table(archive):
    line = ed.Timeline(archive, WALK, 4)
    line.duplicate(0)
    line.set_duration(1, 300)
    assert len(line.steps) == 5 and line.steps[1]["duration_ms"] == 300
    line.document(1).stroke([(0, 0)], RED)
    assert line.document(0).pick(0, 0) != RED
    assert len(ed.Timeline(archive, WALK, 2).steps) == 4               # outra escala não muda
    assert len(archive.animation(WALK)["frames"]) == 4                 # original também não
    assert ed.light_table(line, 2).getchannel("A").getextrema()[1] > 0
    assert line.undo() and line.undo() and len(line.steps) == 4
    assert line.redo() and len(line.steps) == 5


def test_export_each_scale(tmp_path, archive):
    items = [i for s in ed.SCALES for i in ed.export_items(archive, [WALK, "demo:grama:base"], s)]
    path = export.write_zip(tmp_path / "m.zip", items)
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        for s in ed.SCALES:
            man = next(n for n in names if n.startswith(f"x{s}/demo_concha") and n.endswith("manifesto.json"))
            doc = json.loads(z.read(man))
            first = doc["frames"][0]
            assert first["logical_size"] == [24, 32] and first["size"] == [24 * s, 32 * s]
            assert first["anchor"] == [12 * s, 31 * s] and first["logical_anchor"] == [12, 31]
            folder = man.rsplit("/", 1)[0]
            im = Image.open(io.BytesIO(z.read(f"{folder}/quadros/000.png")))
            assert im.convert("RGBA").getpixel((0, 0))[3] == 0
            assert Image.open(io.BytesIO(z.read(f"{folder}/animacao.gif"))).n_frames == 4
