#!/usr/bin/env python3
"""Procedural original-art pilot: consistent rig, automatic RGBA frames + atlas.
No model downloads, image generation service, game data or manual drawing.
The test rig is an original geometric animation mannequin, not final anime art.
"""
import argparse
import math
import sys
from pathlib import Path
from PIL import Image, ImageDraw
from sprite_studio_hd import load_layout, pack, new_dir

# Independent reusable poses. Later backend can consume artist-owned rig motion.
POSES = {"idle": (0, 0, 0, 0), "step_a": (-13, 13, 16, -16),
         "step_b": (13, -13, -16, 16)}


def render(f, k):
    # A compact, original lavender/teal exploration automaton.
    # One common rig, all poses use identical colors/head/body proportions.
    name = f["id"]
    if name not in POSES:
        raise ValueError(f"no automatic pose registered for {name}")
    _, _, w, h = f["rect"]
    ax, ay = f["anchor"]
    if ax < 12 or w-ax < 12 or ay < 29 or h-ay < 2:
        raise ValueError(f"{name}: original test rig requires x margin 12, y margin 29/2; no automatic stretch")
    supersample = 3
    scale = k*supersample
    im = Image.new("RGBA", (w*scale, h*scale))
    d = ImageDraw.Draw(im)
    ink = "#19273f"; teal = "#4bc1b5"; light = "#9ce8d9"
    violet = "#8379bc"; shade = "#504979"; gold = "#ffd68a"
    def pt(x,y): return (round((ax+x)*scale),round((ay+y)*scale))
    def ellipse(x0,y0,x1,y1,color):
        d.ellipse((*pt(x0,y0),*pt(x1,y1)),fill=color,outline=ink,width=max(1,round(scale*.55)))
    def poly(coords,color):
        points=[pt(x,y) for x,y in coords]
        d.polygon(points,fill=color)
        d.line(points+[points[0]],fill=ink,width=max(1,round(scale*.55)),joint="curve")
    def limb(x,y,length,angle,color,width):
        q=math.radians(angle)
        end=(x+length*math.sin(q),y+length*math.cos(q))
        d.line([pt(x,y),pt(*end)],fill=ink,width=round((width+.8)*scale))
        d.line([pt(x,y),pt(*end)],fill=color,width=round(width*scale))
        return end
    a,b,c,e=POSES[name]
    # Legs pivot on a common pelvis; foot endpoint stays inside logical canvas.
    for x,ang,col in ((-4,a,shade),(4,b,violet)):
        ex,ey=limb(x,-11,7,ang,col,3.0)
        footx=ex+1.7*math.sin(math.radians(ang))
        ellipse(footx-2.2, -4.5, footx+2.2,-.4, teal)
    # Back arm, torso, front arm and face use a common layer order.
    ex,ey=limb(-7,-18,7,c,shade,3)
    ellipse(ex-1.5,ey-1.5,ex+1.5,ey+1.5,light)
    poly([(-6,-21),(6,-21),(8,-14),(4,-10),(-4,-10),(-8,-14)],violet)
    poly([(-6,-20),(0,-20),(0,-11),(-4,-11),(-7,-14)],shade)
    ellipse(-2,-17,2,-13,gold)
    ex,ey=limb(7,-18,7,e,teal,3)
    ellipse(ex-1.5,ey-1.5,ex+1.5,ey+1.5,light)
    ellipse(-7.5,-27.5,7.5,-18,teal)
    poly([(-7,-24),(-4,-26.5),(4,-26.5),(6,-24),(3,-21),(-4,-21)],light)
    poly([(-5,-25),(5,-25),(4,-22),(-4,-22)],ink)
    # Identical expression throughout the motion.
    ellipse(-3.8,-24.5,-1.2,-22.8,gold)
    ellipse(1.2,-24.5,3.8,-22.8,gold)
    return im.resize((w*k,h*k),Image.Resampling.LANCZOS)


def generate(layout, output):
    # Validate all frames before touching the destination.
    images=[(f,render(f,layout["factor"])) for f in layout["frames"]]
    output=new_dir(output)
    frames=output/"frames"
    frames.mkdir()
    for f,im in images:
        im.save(frames/(f["id"]+".png"))
    return pack(layout,frames,output/"export")


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("layout")
    p.add_argument("output")
    a=p.parse_args()
    try:
        result=generate(load_layout(a.layout),a.output)
        print(f"automatic: {len(result['frames'])} frames, atlas and GIF; no manual drawing")
        return 0
    except (OSError,ValueError,KeyError,TypeError) as exc:
        print(f"sprite-auto: {exc}",file=sys.stderr)
        return 1
if __name__=="__main__":
    sys.exit(main())
