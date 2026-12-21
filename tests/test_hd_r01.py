import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("inventory", ROOT/"tools/hd_r01.py")
hd = importlib.util.module_from_spec(spec)
spec.loader.exec_module(hd)


def fixture():
    # Synthetic tables and two actors sharing a bitmap. No commercial data.
    table = bytearray(65536)
    struct.pack_into('<H',table,0xffe0,0x100)
    table[0x100:0x103] = bytes([0,0,0xc1])
    actor = struct.pack('<BBH',0,1,1) + bytes(48+64+40)
    return [(37,0x240000,table),(36,65536,bytes(12+64)),
            (15,0,actor),(15,1,actor),(13,0,bytes([1,1,0,0,0,0,5])),
            (7,8,b"mock"),(8,1,b"ignore_me")]


def build(entries):
    directory = bytearray(struct.pack('<4sII',b'CTAS',3,len(entries)))
    payload = bytearray()
    for t,i,blob in entries:
        directory.extend(struct.pack('<IIII',t,i,12+len(entries)*16+len(payload),len(blob)))
        payload.extend(blob)
    return directory+payload


class Audit(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.dat = self.root/'ct_assets.dat'
        self.dat.write_bytes(build(fixture()))

    def test_shared(self):
        r = hd.inspect_file(self.dat)
        self.assertEqual([r['resumo'][k] for k in ('sprites','folhas','repeticoes','sequencias')],[2,1,1,1])
        self.assertEqual(r['por_tipo']['MAP'],1)
        self.assertEqual(len(r['avisos']),1)
        self.assertEqual([f['sprite'] for f in r['quadros']],[0,1])
        self.assertEqual(r['folhas'][0]['altura_4x'],32)

    def test_private_export(self):
        original = self.dat.read_bytes()
        r = hd.inspect_file(self.dat)
        out = hd.export(r,self.root)
        self.assertNotEqual(out,hd.export(r,self.root))
        self.assertEqual(json.loads((out/'inventario.json').read_text(encoding='utf8')),r)
        self.assertEqual(len(list(out.glob('*.csv'))),4)
        self.assertNotIn('ignore_me',str(r))
        self.assertEqual(self.dat.read_bytes(),original)

    def test_no_git(self):
        (self.root/'.git').mkdir()
        with self.assertRaises(ValueError):
            hd.export({},self.root/'sub')

    def test_bad_directory(self):
        raw = build(fixture())
        for item in (raw[:-1],raw[:10],build(fixture()*2),b'CTAS'+bytes(50)):
            with self.assertRaises(ValueError):
                hd.validate(item)

    def test_overlap(self):
        d = build(fixture())
        d[36:40] = d[20:24]
        with self.assertRaises(ValueError):
            hd.validate(d)

    def test_animation(self):
        rows = fixture()
        rows[4] = (13,0,bytes([1,2,0]))
        self.dat.write_bytes(build(rows))
        with self.assertRaises(ValueError):
            hd.inspect_file(self.dat)

    def test_types(self):
        import re
        header = (ROOT/'motor/src/assets.h').read_text(encoding='utf8')
        for n,name in hd.TYPES.items():
            self.assertRegex(header,rf'#define\s+CT_ASSET_{name}\s+{n}\b')

    def test_find(self):
        sub = self.root/'Downloads'/'Game'
        sub.mkdir(parents=True)
        path = sub/self.dat.name
        self.dat.rename(path)
        self.assertEqual(hd.locate(self.root),path)
