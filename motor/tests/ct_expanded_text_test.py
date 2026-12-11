#!/usr/bin/env python3
"""Real dialogue scanner and LZ decoder, using synthetic images only."""
import pathlib, sys, struct, unittest, hashlib, os, py_compile, tempfile
from unittest.mock import patch
ROOT=pathlib.Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
sys.path.insert(0,str(ROOT/"assets"))
from ctlib.expanded import canonical_offset, code_pointer_consensus
from ctlib import rom as romlib
import text as dialogue
import sprites, script

def make(size, table_bank, script_bank):
    rom=bytearray(size)
    table=canonical_offset((table_bank<<16)|0x2000,size)
    loc=canonical_offset((script_bank<<16)|0x1000,size)
    # A real LZ literal packet: 9 bytes, flag zero + 8 literal bytes, terminator.
    body=bytes((0xB8,0,0x20,table_bank,0,0,0,0))
    packet=struct.pack("<H",9)+b"\x00"+body+b"\x00"
    rom[loc:loc+len(packet)]=packet
    rom[0x3CF9F0:0x3CF9F3]=bytes((0,0x10,script_bank))
    for i in range(256):
        struct.pack_into("<H",rom,table+i*2,0x4000+i*4)
        p=(table&~0xFFFF)+0x4000+i*4
        rom[p:p+4]=bytes((0xA0+i%26,0xBA,0,0))
    return rom,table,loc

class Expanded(unittest.TestCase):
    def test_banks(self):
        for addr,size,off in [(0xC00000,0x400000,0),(0xFFFFFF,0x400000,0x3FFFFF),(0x400000,0x800000,0x400000),(0x44ABCD,0x800000,0x44ABCD),(0x7DFFFF,0x800000,0x7DFFFF),(0x400000,0x400000,None),(0x7E0000,0x800000,None),(0x7F0000,0x800000,None),(0x008000,0x800000,None),(0x1000000,0x800000,None)]:
            self.assertEqual(canonical_offset(addr,size),off)
    def test_legacy_extract(self):
        rom,table,loc=make(0x400000,0xC1,0xC2)
        self.assertEqual(sprites.get_entries_3byte(rom,0x3CF9F0,1),[loc])
        found=dialogue.scan_dialogue_tables(rom,[""]*128)
        self.assertEqual(list(found),[table])
        self.assertEqual(len(found[table]),256)
        self.assertEqual(found[table][0],"Aa")
        self.assertEqual(found[table][255],"Va")
    def test_expanded_extract(self):
        rom,table,loc=make(0x800000,0x44,0x42)
        self.assertEqual(sprites.get_entries_3byte(rom,0x3CF9F0,1),[loc])
        found=dialogue.scan_dialogue_tables(rom,[""]*128)
        self.assertEqual(list(found),[table])
        self.assertEqual(found[table][0],"Aa")
        self.assertEqual(found[table][255],"Va")
        self.assertEqual(dialogue.scan_dialogue_tables(rom[:0x400000],[""]*128),{})
    def test_relocated_locations_and_world_names(self):
        rom=bytearray(0x800000)
        for low,bank in ((0x02567B,0x025681),(0x0269A1,0x0269A7)):
            struct.pack_into("<H",rom,low,0x0000)
            rom[bank]=0x46
        base=0x460000
        for i in range(112):
            ptr=0x0400+i*2
            struct.pack_into("<H",rom,base+i*2,ptr)
            target=(base&~0xFFFF)+ptr
            rom[target:target+2]=bytes((0xA0+i%26,0))
        names=dialogue.location_names(rom,[""]*128)
        worlds=dialogue.world_names(rom,[""]*128)
        self.assertEqual(len(names),112)
        self.assertEqual(worlds,names[106:112])
        self.assertEqual(dialogue.location_table_start(rom),base)

    def test_relocated_item_and_tech_description_tables(self):
        rom=bytearray(0x800000)
        struct.pack_into("<H",rom,0x02F318,0x0000); rom[0x02F31E]=0x45
        for low,bank in ((0x02BE64,0x02BE6A),(0x0D0323,0x0D032A)):
            struct.pack_into("<H",rom,low,0x8000); rom[bank]=0x45
        item_base=code_pointer_consensus(rom,((0x02F318,0x02F31E),))
        tech_base=code_pointer_consensus(rom,((0x02BE64,0x02BE6A),(0x0D0323,0x0D032A)))
        self.assertEqual(item_base,0x450000)
        self.assertEqual(tech_base,0x458000)
        for base,count,first in ((item_base,242,0x0400),(tech_base,0x7A,0x8200)):
            for i in range(count):
                ptr=first+i*2
                struct.pack_into("<H",rom,base+i*2,ptr)
                target=(base&~0xFFFF)+ptr
                rom[target:target+2]=bytes((0xA0+i%26,0))
            decoded=dialogue.read_string_list(rom,base,count,[""]*128,namesub=True,require_after_table=True)
            self.assertEqual(len(decoded),count)
            self.assertEqual(decoded[0],"A")
            self.assertEqual(decoded[-1],chr(0x41+(count-1)%26))

    def test_optional_description_blobs(self):
        rom=bytearray(0x800000)
        struct.pack_into("<H",rom,0x02F318,0); rom[0x02F31E]=0x45
        for low,bank in ((0x02BE64,0x02BE6A),(0x0D0323,0x0D032A)):
            struct.pack_into("<H",rom,low,0x8000); rom[bank]=0x45
        rom[0x0260E6+0xF4-0xA0]=1
        for base,count,ptr in ((0x450000,242,0x0400),(0x458000,122,0x8200)):
            for i in range(count):
                struct.pack_into("<H",rom,base+2*i,ptr)
            rom[0x450000+ptr:0x450000+ptr+3]=bytes((0xA0,0xF4,0))
        items,techs=list(dialogue.menu_description_blobs(rom,[""]*128))
        self.assertEqual(items,(0,(bytes((0x41,0xF4))+bytes(34))*242))
        self.assertEqual(techs,(1,(bytes((0x41,0xF4))+bytes(30))*122))
        rom[0x450400:0x450425]=bytes((0xA0,))*36+bytes(1)
        with self.assertRaises(ValueError):
            list(dialogue.menu_description_blobs(rom,[""]*128))

    def test_pointer_consensus_rejects_mismatch_and_nonrom_bank(self):
        rom=bytearray(0x800000)
        struct.pack_into("<H",rom,0x02567B,0x0000); rom[0x025681]=0x46
        struct.pack_into("<H",rom,0x0269A1,0x0000); rom[0x0269A7]=0x45
        with self.assertRaises(ValueError):
            code_pointer_consensus(rom,((0x02567B,0x025681),(0x0269A1,0x0269A7)))
        rom[0x025681]=0x7E
        with self.assertRaises(ValueError):
            code_pointer_consensus(rom,((0x02567B,0x025681),))

    def test_ct_vwf_c_literal_preserves_extra_glyphs(self):
        rom=bytearray(0x400000)
        rom[0x0260E6+0xF4-0xA0]=1
        rom[0x1000:0x1002]=bytes((0xF4,0))
        dialogue.use_extra_glyphs(rom)
        decoded=dialogue.decode_string(rom,0x1000,[""]*128)
        self.assertEqual(decoded,chr(0xE0F4))
        self.assertEqual(dialogue.vwf_bytes(decoded),bytes((0xF4,)))
        self.assertEqual(dialogue.c_string_literal(decoded),'"\\xF4"""')
        self.assertEqual(dialogue.vwf_bytes("A”♫♥…∞"),bytes((0x41,0xE2,0xEE,0xF0,0xF1,0xF2)))
        dialogue.use_extra_glyphs(bytearray(0x400000))
        with self.assertRaises(ValueError):
            dialogue.vwf_bytes("á")

    def test_expanded_rom_verify_requires_exact_bridge_hash(self):
        image=bytes(0x800000)
        digest=hashlib.sha1(image).hexdigest()
        with patch.dict(os.environ,{"CT_ROM_PONTE_SHA1":digest}):
            self.assertIs(romlib.verify(image),image)
        for invalid in ("", "0"*40):
            with patch.dict(os.environ,{"CT_ROM_PONTE_SHA1":invalid}):
                with self.assertRaises(romlib.RomError):
                    romlib.verify(image)

    def test_generator_scripts_compile_without_rom(self):
        paths = [
            ROOT / "tools/ctlib/expanded.py",
            ROOT / "tools/ctlib/rom.py",
            ROOT / "assets/text.py",
            ROOT / "assets/extract_assets.py",
            ROOT / "tools/gen/menu_desc.py",
            ROOT / "tools/gen/menu_techrom.py",
        ]
        with tempfile.TemporaryDirectory() as tmp:
            for index, path in enumerate(paths):
                py_compile.compile(str(path), cfile=str(pathlib.Path(tmp) / ("%d.pyc" % index)), doraise=True)

    def test_description_generators_preserve_layout_and_reject_overflow(self):
        # Execute the actual generators with synthetic decoded strings, not a ROM dump.
        import runpy
        from contextlib import redirect_stdout
        import io
        image = bytes(0x800000)
        for filename, count, width, table in (
                ("menu_desc.py", 242, 36, "ctItemDesc"),
                ("menu_techrom.py", 0x7A, 32, "ctTechDesc")):
            with self.subTest(generator=filename), tempfile.TemporaryDirectory() as tmp:
                old = os.getcwd()
                try:
                    os.chdir(tmp)
                    pathlib.Path("src/data").mkdir(parents=True)
                    output = pathlib.Path("src/data") / filename.replace(".py", ".h")
                    values = [""] * count
                    values[0] = "A" * (width - 2) + chr(0xE0F4)
                    with patch.object(romlib, "load", return_value=image), \
                         patch.object(dialogue, "use_extra_glyphs"), \
                         patch.object(dialogue, "load_dict", return_value=[""] * 128), \
                         patch.object(dialogue, "code_pointer_consensus", return_value=0x450000), \
                         patch.object(dialogue, "read_string_list", return_value=values), \
                         redirect_stdout(io.StringIO()):
                        runpy.run_path(str(ROOT / "tools/gen" / filename))
                        original = output.read_bytes()
                        self.assertIn(("%s[%d][%d]" % (table, count, width)).encode(), original)
                        self.assertIn(bytes((92,)) + b"xF4", original)
                        values[0] = "A"
                        runpy.run_path(str(ROOT / "tools/gen" / filename))
                        short = output.read_bytes()
                        self.assertIn(("%s[%d][%d]" % (table, count, width)).encode(), short)
                        values[0] = "A" * width
                        with self.assertRaises(ValueError):
                            runpy.run_path(str(ROOT / "tools/gen" / filename))
                        self.assertEqual(output.read_bytes(), short)
                finally:
                    os.chdir(old)

    def test_interaction(self):
        for size,bank,expected in [(0x400000,0xC1,0x12000),(0x800000,0x44,0x442000),(0x400000,0x44,None)]:
            body=bytes((0xB8,0,0x20,bank,0xBB,5,0,0))
            cap={"table":None,"dialog":[],"rom_size":size}
            objs=[[0]*16]
            script.run_func(body,objs,0,0,script.Mem(),script._new_actors(objs),cap=cap)
            self.assertEqual(cap["table"],expected)
            self.assertEqual(cap["dialog"],[5])

if __name__=="__main__":
    unittest.main(verbosity=2)
