#!/usr/bin/env python3
"""Actual first-run coordinator + real cross-branch receipt verifier, synthetic data only."""
import hashlib
import importlib.util
import json
from pathlib import Path
import sys
import tarfile
import tempfile
from unittest.mock import patch


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, Path(path).resolve())
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


first = load("first", sys.argv[1])
producer = load("producer", sys.argv[2])
assets = b"synthetic original assets"
sha = hashlib.sha256(assets).hexdigest()
setup_code = """import argparse
from pathlib import Path
p = argparse.ArgumentParser()
p.add_argument('--rom')
p.add_argument('--no-build', action='store_true')
p.add_argument('--no-steam', action='store_true')
p.add_argument('--out')
a = p.parse_args()
Path('build').mkdir()
exe = Path('build/ct')
exe.write_bytes(b'synthetic oracle not executed')
exe.chmod(0o700)
Path('Chrono_Trigger_USA_SNES.sfc').write_bytes(b'copy of synthetic input')
Path(a.out, 'ct_assets.dat').write_bytes(b'synthetic original assets')
"""
with tempfile.TemporaryDirectory() as tmp:
    root = Path(tmp)
    kit, work, data = root/"kit", root/"work", root/"data"
    (kit/"tools").mkdir(parents=True)
    (kit/"tools/setup.py").write_text(setup_code)
    archive = kit/"motor-fonte.tar"
    with tarfile.open(archive, "w") as tf:
        tf.add(kit/"tools/setup.py", arcname="tools/setup.py")
    manifest = kit/"motor-fonte.json"
    manifest.write_text(json.dumps({"formato":"trsfonte/1","commit":"a"*40,
                                    "sha256":first.recibos.digest(archive)}))
    rom = root/"fixture.sfc"
    rom.write_bytes(b"synthetic fixture, not commercial ROM")
    args = ["first", "--rom", str(rom), "--dados", str(data), "--trabalho", str(work)]
    expected = {"ct_assets.dat":{"sha256":sha,"bytes":len(assets)}}
    with patch.object(first,"AQUI",str(kit)), patch.object(first,"confere_rom",return_value=(True,"fixture only")), \
            patch.object(first,"esperado",return_value=expected), patch.object(first,"passo_sprites",return_value=0), \
            patch.object(first,"conferir",return_value=0), patch.object(sys,"argv",args):
        assert first.main() == 0
        assert producer.validar_base(str(data))["commit"] == "a"*40
        assert first.recibos.conferir(data)
        assert not work.exists()
        assert not list(data.rglob("*.sfc"))
        assert rom.read_bytes() == b"synthetic fixture, not commercial ROM"
        assert (data/"ct_assets.dat").read_bytes() == assets
        assert first.main() == 0  # valid existing receipt can skip
        (data/"motor-base.json").unlink()
        assert first.main() == 0  # upgrade legacy base by full regeneration
        assert first.recibos.conferir(data)
        (data/"arvore/build/ct").write_bytes(b"tampered")
        assert not first.recibos.conferir(data)
        assert first.main() == 0
        assert first.recibos.conferir(data)
        # A corrupt archive must fail before touching the already installed base.
        old = (data/"motor-base.json").read_bytes()
        valid_archive = archive.read_bytes()
        archive.write_bytes(b"tampered archive")
        with patch.object(sys,"argv",args+["--refazer"]):
            assert first.main() == 2
        assert (data/"motor-base.json").read_bytes() == old
        assert first.recibos.conferir(data)
        assert not work.exists()
        assert (data/"ct_assets.dat").read_bytes() == assets
        # Rejected output hash must never install or issue a receipt.
        archive.write_bytes(valid_archive)
        other = root/"other"
        wrong = {"ct_assets.dat":{"sha256":"0"*64,"bytes":len(assets)}}
        with patch.object(first,"esperado",return_value=wrong), patch.object(sys,"argv",["first","--rom",str(rom),"--dados",str(other),"--trabalho",str(work)]):
            assert first.main() == 3
        assert not (other/"motor-base.json").exists()
        assert not (other/"ct_assets.dat").exists()
        assert not work.exists()
    print("first-run coordinator: synthetic extraction, receipt, reuse, regeneration, tamper rejection, cleanup OK")
