import copy
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
from PIL import Image, ImageDraw

TOOLS = Path(__file__).resolve().parents[1] / "tools"
spec = importlib.util.spec_from_file_location("studio", TOOLS / "sprite_studio_hd.py")
studio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(studio)

class StudioTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.layout = studio.load_layout(TOOLS / "sprite_studio_hd_demo.json")
    def load(self, data):
        p = self.root / "layout.json"
        p.write_text(json.dumps(data))
        return studio.load_layout(p)
    def art(self):
        studio.templates(self.layout, self.root / "work")
        d = self.root / "work/frames"
        for i,f in enumerate(self.layout["frames"]):
            im = Image.new("RGBA", (128,128))
            # Abstract synthetic test marker: same pivot, varying pose; no game artwork.
            dr = ImageDraw.Draw(im)
            dr.rectangle((40+i*3,20,80,95),fill=(10,100+i*20,220,255))
            dr.rectangle((60,110,67,115),fill=(255,200,10,255))
            im.save(d / (f["id"]+".png"))
        return d
    def test_round_trip_and_pivot(self):
        d = self.art()
        r = studio.pack(self.layout,d,self.root/"result")
        self.assertEqual(r["pixel_size"],[384,128])
        self.assertEqual(r["preview_pivot"],[64,116])
        self.assertFalse(r["runtime_compatible"])
        with Image.open(self.root/"result/atlas.png") as atlas:
            for i,f in enumerate(self.layout["frames"]):
                with Image.open(d/(f["id"]+".png")) as frame:
                    self.assertEqual(atlas.crop((128*i,0,128*(i+1),128)).tobytes(),frame.tobytes())
        with Image.open(self.root/"result/preview.gif") as gif:
            self.assertEqual(gif.n_frames,3)
            for i,duration in enumerate([200,120,120]):
                gif.seek(i)
                self.assertEqual(gif.info["duration"],duration)
    def test_split_round_trip(self):
        d = self.art()
        studio.pack(self.layout,d,self.root/"result")
        studio.split(self.layout,self.root/"result/atlas.png",self.root/"split")
        for f in self.layout["frames"]:
            name = f["id"]+".png"
            with Image.open(d/name) as a, Image.open(self.root/"split"/name) as b:
                self.assertEqual(a.tobytes(), b.tobytes())
    def test_overlap(self):
        l = copy.deepcopy(self.layout)
        l["frames"][1]["rect"][0] = 31
        with self.assertRaisesRegex(ValueError,"overlaps"):
            self.load(l)
    def test_duplicate_identifier(self):
        l = copy.deepcopy(self.layout)
        l["frames"][1]["id"] = "IDLE"
        with self.assertRaisesRegex(ValueError,"duplicate"):
            self.load(l)
    def test_factor(self):
        self.layout["factor"]=8
        with self.assertRaises(ValueError): self.load(self.layout)
    def test_wrong_dimensions(self):
        d = self.art()
        Image.new("RGBA",(127,128)).save(d/"idle.png")
        with self.assertRaisesRegex(ValueError,"no auto-resize"):
            studio.pack(self.layout,d,self.root/"result")
        self.assertFalse((self.root/"result").exists())
    def test_opaque(self):
        d = self.art()
        Image.new("RGBA",(128,128),(255,0,0,255)).save(d/"idle.png")
        with self.assertRaisesRegex(ValueError,"transparent"):
            studio.pack(self.layout,d,self.root/"result")
    def test_empty(self):
        d = self.art()
        Image.new("RGBA",(128,128)).save(d/"idle.png")
        with self.assertRaisesRegex(ValueError,"empty"):
            studio.pack(self.layout,d,self.root/"result")
if __name__ == "__main__":
    unittest.main()
