import json
import shutil
import sys
import tempfile
import unittest
from pathlib import Path
from PIL import Image
TOOLS=Path(__file__).resolve().parents[1]/"tools"
sys.path.insert(0,str(TOOLS))
from sprite_studio_blender import generate, validate
from sprite_studio_hd import load_layout

class BlenderTest(unittest.TestCase):
    def setUp(self):
        self.path=TOOLS/"sprite_studio_hd_demo.json"
        self.layout=load_layout(self.path)

    def test_validation_and_no_output_on_invalid_pose(self):
        self.layout["frames"][0]["id"]="unknown"
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"layout.json"; p.write_text(json.dumps(self.layout))
            dest=Path(d)/"dest"
            with self.assertRaises(ValueError): generate(p,dest)
            self.assertFalse(dest.exists())

    def test_inadequate_margin(self):
        self.layout["frames"][0]["anchor"]=[16,26]
        with self.assertRaises(ValueError): validate(self.layout)

    @unittest.skipUnless(shutil.which("blender"),"requires Blender")
    def test_real_render_pack_and_motion(self):
        with tempfile.TemporaryDirectory() as d:
            dest=Path(d)/"render"
            r=generate(self.path,dest)
            self.assertEqual(r["pixel_size"],[384,128])
            self.assertEqual(r["preview_pivot"],[64,116])
            self.assertFalse(r["runtime_compatible"])
            pixels=[]
            for f in r["frames"]:
                with Image.open(dest/"frames"/(f["id"]+".png")) as im:
                    self.assertEqual(im.mode,"RGBA")
                    self.assertEqual(im.size,(128,128))
                    self.assertEqual(im.getchannel("A").getextrema(),(0,255))
                    pixels.append(im.tobytes())
            self.assertEqual(len(set(pixels)),3)
            with Image.open(dest/"export"/"preview.gif") as im:
                self.assertEqual(im.n_frames,3)
            with self.assertRaises(FileExistsError): generate(self.path,dest)

    @unittest.skipUnless(shutil.which("blender"),"requires Blender")
    def test_rectangular_cell_and_2x_scale(self):
        self.layout.update(factor=2,size=[40,36],frames=[
            {"id":"idle","rect":[0,0,40,36],"anchor":[19,31],"duration_ms":200}])
        with tempfile.TemporaryDirectory() as d:
            path=Path(d)/"layout.json"; path.write_text(json.dumps(self.layout))
            r=generate(path,Path(d)/"render")
            self.assertEqual(r["pixel_size"],[80,72])
            self.assertEqual(r["preview_pivot"],[38,62])

if __name__=="__main__":
    unittest.main()
