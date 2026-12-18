"""Blender-only original articulated automaton renderer. Run in background."""
import json
import math
import sys
from pathlib import Path
import bpy
from mathutils import Vector
from bpy_extras.object_utils import world_to_camera_view

POSES = {"idle": (0, 0, 0, 0), "step_a": (-29, 29, 24, -24),
         "step_b": (29, -29, -24, 24)}

def material(name, color):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*color, 1)
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value = (*color, 1)
    p.inputs["Roughness"].default_value = .75
    return m

def empty(name, pos, parent=None):
    o = bpy.data.objects.new(name, None)
    bpy.context.collection.objects.link(o)
    o.parent = parent
    o.location = pos
    return o

def shape(name, pos, scale, mat, parent, sphere=False):
    if sphere:
        bpy.ops.mesh.primitive_uv_sphere_add(segments=20, ring_count=12)
    else:
        bpy.ops.mesh.primitive_cube_add(size=2)
    o = bpy.context.object
    o.name = name
    o.parent = parent
    o.location = pos
    o.scale = scale
    o.data.materials.append(mat)
    if sphere:
        for p in o.data.polygons:
            p.use_smooth = True
    else:
        bevel = o.modifiers.new("rounded armor", "BEVEL")
        bevel.width = .17
        bevel.segments = 3
        o.modifiers.new("weighted normals", "WEIGHTED_NORMAL")
    return o

def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    ink = material("midnight", (.025,.045,.085))
    teal = material("jade", (.045,.55,.45))
    violet = material("iris", (.29,.19,.61))
    cream = material("amber", (.95,.58,.13))
    pale = material("mint", (.35,.85,.73))
    root = empty("translation pivot", (0,0,0))
    root.rotation_euler.z = math.radians(-32)
    shape("pelvis", (0,0,.88),(.32,.18,.18),ink,root)
    shape("chest", (0,0,1.36),(.45,.23,.4),violet,root)
    shape("chest inset", (0,-.23,1.42),(.22,.045,.2),teal,root)
    shape("chest light", (0,-.28,1.42),(.08,.025,.08),cream,root,True)
    shape("neck", (0,0,1.82),(.17,.16,.12),ink,root)
    shape("helmet", (0,0,2.13),(.40,.30,.34),teal,root,True)
    shape("visor", (0,-.27,2.13),(.32,.065,.15),ink,root)
    for x in (-.14,.14):
        shape("optic", (x,-.338,2.15),(.065,.025,.055),cream,root,True)
    shape("crest", (0,0,2.48),(.14,.16,.09),pale,root)
    pivots=[]
    for sign in (-1,1):
        hip=empty("hip", (sign*.19,0,.91),root)
        shape("upper leg", (0,0,-.25),(.13,.13,.25),violet,hip)
        shape("ankle", (0,0,-.55),(.10,.11,.09),ink,hip,True)
        shape("boot", (0,-.06,-.72),(.16,.22,.11),teal,hip)
        shoulder=empty("shoulder", (sign*.49,0,1.58),root)
        shape("pauldron", (0,0,0),(.17,.19,.17),teal,shoulder,True)
        shape("forearm", (0,0,-.3),(.115,.13,.26),violet,shoulder)
        shape("glove", (0,0,-.60),(.13,.15,.13),pale,shoulder,True)
        pivots.extend((hip,shoulder))
    scene=bpy.context.scene
    scene.render.engine="CYCLES"
    scene.cycles.device="CPU"
    scene.cycles.samples=64
    scene.cycles.use_denoising=False
    scene.render.threads_mode="FIXED"
    scene.render.threads=4
    scene.render.film_transparent=True
    scene.render.image_settings.file_format="PNG"
    scene.render.image_settings.color_mode="RGBA"
    scene.render.resolution_percentage=100
    scene.world=bpy.data.worlds.new("neutral")
    scene.world.use_nodes=True
    scene.world.node_tree.nodes["Background"].inputs["Strength"].default_value=.3
    scene.view_settings.view_transform="Standard"
    def light(name, pos, power, size):
        bpy.ops.object.light_add(type="AREA", location=pos)
        o=bpy.context.object; o.name=name; o.data.energy=power; o.data.shape="DISK"; o.data.size=size
        o.rotation_euler=(Vector((0,0,1.3))-o.location).to_track_quat("-Z","Y").to_euler()
    light("key",(-3,-4,5),450,2.5)
    light("fill",(3,-4,3),170,3.0)
    light("rim",(1,3,4),350,2.0)
    bpy.ops.object.camera_add(location=(0,-8,1.3))
    cam=bpy.context.object; cam.data.type="ORTHO"
    cam.rotation_euler=(math.pi/2,0,0); scene.camera=cam
    return scene,cam,root,pivots

def run(layout, out):
    scene,cam,root,pivots=build()
    # 10 logical pixels per scene unit, independent of output HD multiplier.
    for f in layout["frames"]:
        _,_,w,h=f["rect"]; ax,ay=f["anchor"]
        angles=POSES[f["id"]]
        for o,angle in zip(pivots,angles):
            o.rotation_euler.x=math.radians(angle)
        root.location.z=0
        bpy.context.view_layer.update()
        boots=[o for o in scene.objects if o.name.startswith("boot")]
        floor=min((o.matrix_world @ Vector(v)).z for o in boots for v in o.bound_box)
        root.location.z=-floor
        bpy.context.view_layer.update()
        k=layout["factor"]
        scene.render.resolution_x=w*k
        scene.render.resolution_y=h*k
        cam.data.ortho_scale=max(w,h)/10
        cam.location.x=(w/2-ax)/10
        cam.location.z=(ay-h/2)/10
        bpy.context.view_layer.update()
        projected=world_to_camera_view(scene,cam,Vector((0,0,0)))
        if abs(projected.x*w-ax)>1e-3 or abs((1-projected.y)*h-ay)>1e-3:
            raise ValueError(f"{f['id']}: camera pivot mismatch")
        scene.render.filepath=str(out/(f["id"]+".png"))
        bpy.ops.render.render(write_still=True)

if __name__=="__main__":
    layout_path,out=sys.argv[sys.argv.index("--")+1:]
    run(json.loads(Path(layout_path).read_text()),Path(out).resolve())
