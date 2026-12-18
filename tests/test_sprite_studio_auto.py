import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest
from PIL import Image
TOOLS=Path(__file__).resolve().parents[1]/"tools"
sys.path.insert(0,str(TOOLS))
from sprite_studio_auto import generate,render
from sprite_studio_hd import load_layout

class AutoTest(unittest.TestCase):
    def setUp(self):
        self.layout=load_layout(TOOLS/"sprite_studio_hd_demo.json")
    def test_all_frames_without_artist(self):
        with tempfile.TemporaryDirectory() as d:
            output=Path(d)/"generated"
            r=generate(self.layout,output)
            self.assertEqual(len(r["frames"]),3)
            self.assertEqual(r["pixel_size"],[384,128])
            self.assertEqual(r["preview_pivot"],[64,116])
            self.assertFalse(r["runtime_compatible"])
            with Image.open(output/"export/preview.gif") as im:
                self.assertEqual(im.n_frames,3)
            self.assertEqual(len(list((output/"frames").glob("*.png"))),3)
    def test_determinism_and_motion(self):
        f=self.layout["frames"]
        a=render(f[0],4)
        b=render(f[1],4)
        self.assertEqual(a.tobytes(),render(f[0],4).tobytes())
        self.assertNotEqual(a.tobytes(),b.tobytes())
        self.assertEqual(a.size,b.size)
    def test_unknown_or_undersized_pose_refused(self):
        f=self.layout["frames"][0].copy()
        f["id"]="missing"
        with self.assertRaises(ValueError):render(f,4)
        f["id"]="idle";f["anchor"]=[1,1]
        with self.assertRaises(ValueError):render(f,4)
if __name__=="__main__":unittest.main()
