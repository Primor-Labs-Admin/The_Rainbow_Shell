"""Offline orchestration of a single original rig and unmodified HD packer."""
import argparse
import subprocess
import sys
from pathlib import Path
from sprite_studio_hd import load_layout, pack, new_dir, read_art

POSES={"idle","step_a","step_b"}

def validate(layout):
    for f in layout["frames"]:
        _,_,w,h=f["rect"]
        ax,ay=f["anchor"]
        if f["id"] not in POSES:
            raise ValueError(f"unknown rig pose: {f['id']}")
        if ax < 12 or w-ax < 12 or ay < 28 or h-ay < 2:
            raise ValueError(f"{f['id']}: insufficient canvas around pivot; no stretching")

def generate(layout_path, output, blender="blender"):
    layout=load_layout(layout_path)
    validate(layout)
    output=new_dir(output)
    frames=output/"frames"
    frames.mkdir()
    script=Path(__file__).with_name("sprite_studio_blender_scene.py").resolve()
    log=output/"render.log"
    with log.open("wb") as fp:
        subprocess.run([blender,"-b","--factory-startup","--python-exit-code","1",
                        "--python",str(script),"--",str(Path(layout_path).resolve()),
                        str(frames.resolve())],stdout=fp,stderr=subprocess.STDOUT,
                       check=True,timeout=300)
    for f in layout["frames"]:
        _,_,w,h=f["rect"]
        k=layout["factor"]
        art=read_art(frames/(f["id"]+".png"),(w*k,h*k))
        left,top,right,bottom=art.getchannel("A").getbbox()
        if left<1 or top<1 or right>=art.width or bottom>=art.height:
            raise ValueError(f"{f['id']}: silhouette clips canvas")
    return pack(layout,frames,output/"export")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("layout")
    p.add_argument("output")
    p.add_argument("--blender",default="blender")
    a=p.parse_args()
    try:
        r=generate(a.layout,a.output,a.blender)
        print(f"{len(r['frames'])} original 3D poses; runtime disabled")
        return 0
    except (ValueError,OSError,subprocess.SubprocessError) as exc:
        print(f"sprite-blender: {exc}",file=sys.stderr)
        return 1

if __name__=="__main__":
    sys.exit(main())
