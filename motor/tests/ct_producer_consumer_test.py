#!/usr/bin/env python3
"""Exercise the real external CTMD producer and the native consumer, no game data."""
import importlib.util
import os
import pathlib
import struct
import subprocess
import sys
import tempfile

producer_path = pathlib.Path(sys.argv[2]).resolve()
spec = importlib.util.spec_from_file_location("external_ctmodmotor", producer_path)
producer = importlib.util.module_from_spec(spec)
spec.loader.exec_module(producer)

def container(value):
    return b"CTAS" + struct.pack("<II", 3, 1) + struct.pack("<IIII", 37, 0, 28, 1) + bytes((value,))

with tempfile.TemporaryDirectory() as tmp:
    root = pathlib.Path(tmp)
    mods = root / "installed"
    (mods / "x").mkdir(parents=True)
    manifest = mods / "x" / "mod.json"
    manifest.write_text('{"id":"x","options":[{"id":"on","patches":[]}]}', encoding="utf-8")
    pure, modified = root / "ct_assets.dat", root / "synthetic_modified.dat"
    pure.write_bytes(container(18))
    modified.write_bytes(container(52))
    origin = producer.proveniencia(str(pure), "x=on", str(mods))
    producer.terminar(str(root), str(pure), str(modified), "x=on", str(root / "unused"), True, bytes((52,)), origem=origin)
    diff = root / "mods" / "x=on.ctmd"
    assert producer.cache_valido(str(diff), origin)
    env = dict(os.environ, CT_MODS="x=on", CT_MODS_DIR=str(mods),
               CT_MODS_DADOS=str(diff.parent), CT_MODS_REQUIRE_CTMD="1")
    def check(rc, byte, selection="x=on"):
        subprocess.run([sys.argv[1], str(pure), str(rc), str(byte)],
                       env=dict(env, CT_MODS=selection), check=True)
        assert pure.read_bytes() == container(18)
    check(1, 52)
    check(0, 18, "")
    manifest.write_text('{"id":"x","options":[{"id":"on","patches":[]}]} ', encoding="utf-8")
    check(-1, 18)
print("3 controles produtor externo -> consumidor C: OK")
