#!/usr/bin/env python3
"""Controles sintéticos: nenhuma ROM comercial nem dados do jogo."""
import hashlib
import importlib.util
import json
import pathlib
import tempfile
import unittest
import warnings
import zipfile
from unittest.mock import patch

ROOT = pathlib.Path(__file__).resolve().parents[1]
def load(name):
    spec = importlib.util.spec_from_file_location(name, ROOT / "tools" / (name + ".py"))
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod
trs = load("trsmod")
apply = load("ctmodapply")
motor = load("ctmodmotor")

class Tests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = pathlib.Path(self.tmp.name) / "test.trsmod"
        self.mod = {"id":"x", "name":"X", "options":[{"id":"off","name":"Off","patches":[]}]}
        self.manifest = {"formato":"trsmod/1","nome":"X","versao":"1","mods":["x"]}
    def make(self, extra=(), manifest=True):
        with warnings.catch_warnings():
            warnings.simplefilter("ignore", UserWarning)
            with zipfile.ZipFile(self.path, "w") as z:
                z.writestr("x/mod.json", json.dumps(self.mod))
                if manifest:
                    z.writestr("pacote.json", json.dumps(self.manifest))
                for p,d in extra:
                    z.writestr(p,d)
    def errors(self):
        return trs.conferir(self.path)[0]
    def test_ctme(self):
        import struct
        valid = b"CTME" + struct.pack("<II", 1, 1) + bytes([1,0,2,3,4,0])
        self.mod["options"].append({"id":"on","name":"On","patches":[],"mapa_edicoes":"mapa.ctme"})
        self.make([("x/mapa.ctme", valid)])
        self.assertEqual(self.errors(), [])
        for broken in (valid[:-1], valid[:-1]+bytes([1]), valid[:4]+struct.pack("<II",1,2)+valid[12:]*2):
            self.make([("x/mapa.ctme",broken)])
            self.assertTrue(self.errors())
        self.make()
        self.assertTrue(self.errors())
        self.mod["options"].pop()
        self.make([("x/mapa.ctme",valid)])
        self.assertTrue(self.errors())

    def test_good(self):
        self.make()
        self.assertEqual(self.errors(), [])
    def test_duplicate(self):
        self.make([("x/mod.json",json.dumps(self.mod))])
        self.assertTrue(any("duplicado" in e for e in self.errors()))
    def test_manifest(self):
        self.make(manifest=False)
        self.assertTrue(self.errors())
        self.manifest["mods"] = ["x","x"]
        self.make()
        self.assertTrue(self.errors())
        self.manifest["mods"] = ["other"]
        self.make()
        self.assertTrue(self.errors())
    def test_path_and_forbidden(self):
        for p in ("x/../out.txt","x/secret.sfc","x/nested.zip"):
            self.make([(p,b"test")])
            self.assertTrue(self.errors())
    def test_symlink(self):
        i = zipfile.ZipInfo("x/link.txt")
        i.create_system = 3
        i.external_attr = 0o120777 << 16
        self.make([(i,b"target")])
        self.assertTrue(any("especial" in e for e in self.errors()))
    def test_scanner_failure(self):
        self.make()
        with patch.object(trs.subprocess, "run", return_value=type("R",(),{"returncode":2,"stdout":""})()):
            self.assertTrue(trs.varrer(self.path,"unused"))
    def test_copy_immutable(self):
        original = bytes(range(64))
        cur = bytearray(original)
        cur[1:4] = b"XYZ"
        m = {"options":[{"id":"on","patches":[{"addr":"C0:0010","copiar":"C0:0001","tamanho":3,"orig_sha256":hashlib.sha256(original[16:19]).hexdigest()}]}]}
        out, why = apply.apply(bytes(cur),m,"on",original=original)
        self.assertIsNone(why)
        self.assertEqual(out[16:19],original[1:4])
        self.assertEqual(out[1:4],b"XYZ")
        m["options"][0]["patches"][0]["tamanho"]=100
        self.assertIsNone(apply.apply(bytes(cur),m,"on",original=original)[0])
    def test_external_root(self):
        root = pathlib.Path(self.tmp.name) / "installed"
        root.mkdir()
        mod = root / "x"
        mod.mkdir()
        manifest = {"id":"x","options":[{"id":"on","patches":[{"addr":"C0:0001","bytes":"FF"}]}]}
        (mod / "mod.json").write_text(json.dumps(manifest))
        rom = bytes(range(64))
        rp = root / "synthetic.bin"
        rp.write_bytes(rom)
        with patch.object(motor, "ROM_SHA1", hashlib.sha1(rom).hexdigest()):
            original, result = motor.imagem_com_mod(str(rp), "x=on", str(root))
            self.assertEqual(original,rom)
            self.assertEqual(result[1],255)
            with self.assertRaises(SystemExit):
                motor.imagem_com_mod(str(rp), "x=on", str(root / "missing"))
            manifest["id"] = "wrong"
            (mod / "mod.json").write_text(json.dumps(manifest))
            with self.assertRaises(SystemExit):
                motor.imagem_com_mod(str(rp), "x=on", str(root))
    def test_selection_paths(self):
        self.assertEqual(motor.canonico("z=on+a=off"),"a=off+z=on")
        for x in ("../a=on","a=../../x","a=on+a=off","a=on+","a=on+a=on"):
            with self.assertRaises(SystemExit):
                motor.canonico(x)

    def test_copy_bad_hash(self):
        m={"options":[{"id":"on","patches":[{"addr":"C0:0010","copiar":"C0:0001","tamanho":3,"orig_sha256":"0"*64}]}]}
        self.assertIsNone(apply.apply(bytes(range(64)),m,"on")[0])

if __name__ == "__main__":
    unittest.main(verbosity=2)
