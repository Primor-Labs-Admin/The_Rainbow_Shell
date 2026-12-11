#!/usr/bin/env python3
"""Cross-branch receipt integration, without game data or executable oracle."""
import importlib.util
from pathlib import Path
import sys
import tarfile
import tempfile


def load(name, path):
    spec = importlib.util.spec_from_file_location(name, Path(path).resolve())
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


issuer, producer = load("receipt", sys.argv[1]), load("producer", sys.argv[2])
with tempfile.TemporaryDirectory() as d:
    base = Path(d)
    (base / "arvore/build").mkdir(parents=True)
    oracle = base / "arvore/build/ct"
    oracle.write_bytes(b"synthetic oracle, not executed")
    oracle.chmod(0o700)
    (base / "ct_assets.dat").write_bytes(b"synthetic assets")
    (base / "setup.py").write_text("# synthetic source\n")
    with tarfile.open(base / "motor-fonte.tar", "w") as f:
        f.add(base / "setup.py", arcname="tools/setup.py")
    expected = issuer.emitir(base, "a"*40)
    assert producer.validar_base(str(base)) == expected
    producer.extrair_fonte(str(base), str(base / "work"))
    assert (base / "work/tools/setup.py").read_bytes() == (base / "setup.py").read_bytes()
    for path in (oracle, base / "ct_assets.dat", base / "motor-fonte.tar"):
        old = path.read_bytes()
        path.write_bytes(old + b"changed")
        try:
            producer.validar_base(str(base))
        except SystemExit:
            pass
        else:
            raise AssertionError("accepted altered input: " + str(path))
        path.write_bytes(old)
    (base / "motor-base.json").unlink()
    try:
        producer.validar_base(str(base))
    except SystemExit:
        pass
    else:
        raise AssertionError("accepted missing receipt")
print("6 synthetic cross-branch receipt controls: OK")
