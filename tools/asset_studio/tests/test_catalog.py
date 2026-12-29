import csv
import hashlib
import io
import json
import socket
import zipfile

import pytest
from PIL import Image

from rainbow_assets import audit, compose, demo, export, hd, importers
from rainbow_assets import taxonomy as tx
from rainbow_assets.model import Archive

WALK = "demo:concha:caminhada"


def tree(path):
    return {p.relative_to(path).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
            for p in path.rglob("*") if p.is_file()}


def test_requires_authorization(tmp_path, source):
    with pytest.raises(PermissionError):
        importers.import_path(Archive(tmp_path / "c"), source)


def test_sources_never_change_and_offline(tmp_path, source, monkeypatch):
    before = tree(source)

    def no_network(*_a, **_k):
        raise AssertionError("tentativa de usar a rede")
    monkeypatch.setattr(socket, "socket", no_network)
    a = Archive(tmp_path / "c")
    importers.import_path(a, source, authorized=True)
    export.export_all_zips(a, tmp_path / "zips", animated=("gif", "webp"))
    assert tree(source) == before


def test_shared_frames_and_duplicates(archive):
    assert len(archive.users_of_frame("demo:concha:f0000")) == 2       # caminhada e repouso
    assert len(archive.frames_of("demo:concha")) == 4
    assert archive.duplicates() == [["demo:concha:f0000", "demo:concha:f0002"]]


def test_classification_and_override_survive_reimport(archive, source):
    assert archive.animation(WALK)["activity"] == "Exploracao/Caminhada"
    grass = "demo:grama:base"
    assert archive.animation(grass)["activity"] == tx.UNKNOWN_ACTIVITY
    archive.override(grass, activity="Eventos/Exclusivo")
    importers.import_path(archive, source, authorized=True)
    assert archive.animation(grass)["activity"] == "Eventos/Exclusivo"
    assert archive.animation(grass)["confidence"] == "manual"
    with pytest.raises(ValueError):
        archive.override(grass, activity="Inventada/Qualquer")


def test_guess_only_exact_names():
    assert tx.guess_activity("caminhada") == ("Exploracao/Caminhada", "provavel")
    assert tx.guess_activity("caminhada_estranha")[0] == tx.UNKNOWN_ACTIVITY


def test_folder_import_keeps_palette_and_bytes(tmp_path, source):
    folder = tmp_path / "solto"
    folder.mkdir()
    raw = (source / "andar_0.png").read_bytes()
    (folder / "q.png").write_bytes(raw)
    a = Archive(tmp_path / "c2")
    importers.import_folder(a, folder)
    fid = next(iter(a.frames))
    assert export.frame_png(a, fid) == raw
    im = Image.open(io.BytesIO(export.frame_png(a, fid)))
    assert im.mode == "P" and im.convert("RGBA").getpixel((0, 0))[3] == 0
    assert a.entity(a.frame(fid)["entity"])["category"] == tx.UNKNOWN_CATEGORY


def test_path_traversal_rejected(tmp_path, source):
    doc = json.loads((source / "rainbow.json").read_text())
    doc["entities"][0]["animations"][0]["frames"][0]["file"] = "../fora.png"
    (source / "rainbow.json").write_text(json.dumps(doc))
    with pytest.raises(ValueError):
        importers.import_path(Archive(tmp_path / "c"), source, authorized=True)


def test_sheet_layout(tmp_path):
    sheet = Image.new("RGBA", (64, 32))
    sheet.putpixel((33, 1), (9, 8, 7, 255))
    sheet.save(tmp_path / "folha.png")
    layout = {"format": "trs-frame-layout/1", "factor": 4, "size": [64, 32], "frames": [
        {"id": "a", "rect": [0, 0, 32, 32], "anchor": [16, 29], "duration_ms": 200},
        {"id": "b", "rect": [32, 0, 32, 32], "anchor": [16, 29], "duration_ms": 120}]}
    (tmp_path / "l.json").write_text(json.dumps(layout))
    a = Archive(tmp_path / "c")
    assert importers.import_path(a, tmp_path / "l.json", sheet=tmp_path / "folha.png", authorized=True) == 2
    assert a.open_image(a.frame("folha:entidade:b")["image"]).getpixel((1, 1)) == (9, 8, 7, 255)


@pytest.mark.parametrize("factor", [2, 4, 8, 16])
def test_nearest_scaling(archive, factor):
    base = archive.open_image(archive.frame("demo:concha:f0000")["image"])
    big = Image.open(io.BytesIO(export.frame_png(archive, "demo:concha:f0000", factor))).convert("RGBA")
    assert big.size == (base.width * factor, base.height * factor)
    assert big.resize(base.size, Image.Resampling.NEAREST).tobytes() == base.tobytes()
    assert {c for _, c in big.getcolors(1 << 16)} == {c for _, c in base.getcolors(1 << 16)}


def test_magenta(archive):
    im = Image.open(io.BytesIO(export.frame_png(archive, "demo:concha:f0000", magenta=True))).convert("RGBA")
    assert im.getpixel((0, 0)) == export.MAGENTA


@pytest.mark.parametrize("kind", ["gif", "webp"])
def test_animation_sequence(archive, kind):
    im = Image.open(io.BytesIO(export.animated_bytes(archive, WALK, kind)))
    assert im.n_frames == 4
    for i in range(4):
        im.seek(i)
        im.load()
        assert im.info["duration"] == 140
    expected = export.aligned(archive, archive.animation(WALK)["frames"])
    im.seek(1)
    assert im.convert("RGBA").getchannel("A").tobytes() == expected[1].getchannel("A").tobytes()


def test_layers_flip_hide_palette(archive):
    fid = archive.animation("demo:brilho:execucao")["frames"][0]["frame"]
    full = compose.render_frame(archive, fid)
    assert len(archive.frame(fid)["layers"]) == 5
    assert compose.render_frame(archive, fid, hidden={0}).tobytes() != full.tobytes()
    night = archive.entity("demo:concha")["palettes"]["noite"]
    a = compose.render_frame(archive, "demo:concha:f0000")
    b = compose.render_frame(archive, "demo:concha:f0000", palette=night)
    assert a.tobytes() != b.tobytes() and a.getchannel("A").tobytes() == b.getchannel("A").tobytes()


def test_export_tree_manifests_match_files(tmp_path, archive):
    export.export_tree(archive, tmp_path / "out")
    meta = tmp_path / "out" / "20_Metadados"
    doc = json.loads((meta / "manifesto.json").read_text())
    rows = list(csv.DictReader((meta / "manifesto.csv").open(encoding="utf-8")))
    assert {f["id"] for f in doc["frames"]} == set(archive.frames) == {r["id"] for r in rows}
    for f in doc["frames"]:
        assert hashlib.sha256(archive.image_path(f["sha256"]).read_bytes()).hexdigest() == f["sha256"]
        im = Image.open(archive.image_path(f["sha256"]))
        assert im.size == (f["width"], f["height"])
    assert (tmp_path / "out/01_Personagens/Concha/Exploracao/Caminhada/caminhada/spritesheet.png").is_file()
    with pytest.raises(FileExistsError):
        export.export_tree(archive, tmp_path / "out")


def test_zips_complete_and_deterministic(tmp_path, archive):
    paths = export.export_all_zips(archive, tmp_path / "a")
    export.export_all_zips(archive, tmp_path / "b")
    assert [p.name for p in paths][:3] == ["01_Personagens.zip", "08_Magias.zip", "12_Tilesets.zip"]
    for p in paths:
        assert p.read_bytes() == (tmp_path / "b" / p.name).read_bytes()
        with zipfile.ZipFile(p) as z:
            assert z.testzip() is None
    with zipfile.ZipFile(paths[-1]) as z:
        doc = json.loads(z.read("20_Metadados/manifesto.json"))
    assert len(doc["frames"]) == len(archive.frames)


def test_hd_validation_versions_and_manifest(tmp_path, archive):
    demo.build_hd(archive, tmp_path / "hd")
    fid = "demo:concha:f0000"
    r = hd.validate(archive, fid)
    assert r["problems"] == [] and r["silhouette_iou"] == 1.0 and r["factor"] == 4
    assert hd.jitter(archive, WALK)["max_jitter"] == 0.0
    assert hd.replacement_manifest(archive, tmp_path / "vazio.zip") == 0
    hd.set_state(archive, fid, "aprovado")
    assert hd.replacement_manifest(archive, tmp_path / "m.zip") == 1
    base = archive.open_image(archive.frame(fid)["image"])
    moved = Image.new("RGBA", (96, 128))
    moved.paste(base.resize((96, 128), Image.Resampling.NEAREST), (12, 0))
    moved.save(tmp_path / "movido.png")
    hd.attach(archive, fid, tmp_path / "movido.png")
    assert hd.latest(archive, fid)["version"] == 2
    assert hd.validate(archive, fid)["problems"]
    assert hd.jitter(archive, WALK)["unstable"]
    Image.new("RGBA", (50, 50)).save(tmp_path / "errado.png")
    hd.attach(archive, fid, tmp_path / "errado.png")
    with pytest.raises(ValueError):
        hd.set_state(archive, fid, "aprovado")


def test_audit_reports_gaps(archive):
    r = audit.coverage(archive)
    assert r["total"]["quadros"] == 11
    assert any("04_Chefes" in g for g in r["lacunas"])
    assert "%" not in r["aviso"].split("portanto")[0]


def test_ct_adapter_refuses_repo_and_no_authorization(tmp_path):
    from rainbow_assets.ct_adapter import import_ct
    with pytest.raises(PermissionError):
        import_ct(Archive(tmp_path / "c"), "x", "y")
    (tmp_path / "repo/.git").mkdir(parents=True)
    with pytest.raises(ValueError):
        import_ct(Archive(tmp_path / "repo/c"), "x", "y", authorized=True)
