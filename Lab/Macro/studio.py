"""Build standalone, script-free Cycles scenes. One Blender frame per recorded sample."""
import bpy
import math
from mathutils import Vector
import numpy as np
from pathlib import Path
import sys

names = ['Sklo', 'Kov', 'Vosk', 'Spojení', 'Voda', 'Olej', 'Med']


def obj(scene, name, data):
    ob = bpy.data.objects.new(name, data)
    scene.collection.objects.link(ob)
    return ob


def look(ob, at):
    ob.rotation_euler = (Vector(at)-ob.location).to_track_quat('-Z', 'Y').to_euler()


def card(scene, at, size, power, color, target):
    light = bpy.data.lights.new('Softbox', 'AREA')
    light.shape = 'RECTANGLE'
    light.size, light.size_y = size
    light.energy, light.color = power, color
    ob = obj(scene, 'Softbox', light)
    ob.location = at
    look(ob, target)


def finish(name, rgb, rough=.35, metal=0, ior=0, grain=0):
    m = bpy.data.materials.new(name)
    m.diffuse_color = (*rgb, .36 if ior else 1)
    m.use_nodes = True
    tree = m.node_tree
    bs = tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value = (*rgb, 1)
    bs.inputs['Roughness'].default_value = rough
    bs.inputs['Metallic'].default_value = metal
    if ior:
        bs.inputs['IOR'].default_value = ior
        bs.inputs['Transmission Weight'].default_value = 1
    if grain:
        coord = tree.nodes.new('ShaderNodeTexCoord')
        noise = tree.nodes.new('ShaderNodeTexNoise')
        bump = tree.nodes.new('ShaderNodeBump')
        tree.links.new(coord.outputs['Object'], noise.inputs[0])
        noise.inputs['Scale'].default_value = 68
        tree.links.new(noise.outputs[0], bump.inputs['Height'])
        bump.inputs['Distance'].default_value = grain
        bump.inputs['Strength'].default_value = .25
        tree.links.new(bump.outputs[0], bs.inputs['Normal'])
    return m


def geometry(scene, name, verts, faces, mat):
    me = bpy.data.meshes.new(name)
    me.from_pydata(verts, [], faces)
    me.materials.append(mat)
    return obj(scene, name, me)


def slab(scene, name, center, size, mat, bevel=0):
    x, y, z = [a/2 for a in size]
    v = [(u, t, w) for w in (-z, z) for u, t in ((-x,-y),(x,-y),(x,y),(-x,y))]
    faces = [(3,2,1,0),(4,5,6,7)] + [(i,(i+1)%4,(i+1)%4+4,i+4) for i in range(4)]
    ob = geometry(scene, name, v, faces, mat)
    ob.location = center
    if bevel:
        edge = ob.modifiers.new('Hrany', 'BEVEL')
        edge.width, edge.segments = bevel, 4
    return ob


def vessel(scene, glass, x, y, depth, thickness, center):
    # A single closed shell. Outer sides, lip, inner sides and two bases.
    v, f = [], [(3,2,1,0),(12,13,14,15)]
    for i, (extra, z) in enumerate([(thickness,-depth-thickness),(thickness,0),(0,0),(0,-depth)]):
        a, b = x+extra, y+extra
        v.extend((center+u,t,z) for u,t in ((-a,-b),(a,-b),(a,b),(-a,b)))
        if i:
            for j in range(4):
                k, l = (i-1)*4+j, (i-1)*4+(j+1)%4
                f.append((k,l,l+4,k+4))
    ob = geometry(scene, 'Nádoba', v, f, glass)
    edge = ob.modifiers.new('Broušené hrany', 'BEVEL')
    edge.width, edge.segments = .012, 3
    return ob


def studio(scene, k):
    pour = k >= 4
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = .1 if pour else .001
    scene.render.engine = 'CYCLES'
    c = scene.cycles
    c.samples, c.max_bounces, c.transmission_bounces = 64, 14, 12
    c.diffuse_bounces, c.glossy_bounces = 2, 4
    c.use_denoising, c.sample_clamp_indirect = True, 6.
    c.caustics_reflective = c.caustics_refractive = False
    scene.render.fps = 12
    scene.render.resolution_x, scene.render.resolution_y = (1600, 960) if k==3 else (1080, 1080)
    scene.render.resolution_percentage = 100
    scene.view_settings.view_transform = 'AgX'
    scene.view_settings.look = 'AgX - Medium High Contrast'
    world = scene.world = bpy.data.worlds.new('Studio')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (.085,.12,.17,1)
    cam = scene.camera = obj(scene, 'Makro', bpy.data.cameras.new('Makro'))
    cam.data.lens = 90 if pour else 95
    cam.data.clip_start = .01
    target = (.15,0,1.79) if pour else (0,0,1.25 if k==3 else .29)
    cam.location = (3,-12.1,4.85) if pour else ((0,-5.7,1.48) if k==3 else (0,-5.,1.8))
    look(cam, target)
    cam.data.dof.use_dof = True
    cam.data.dof.focus_distance = (cam.location-Vector(target)).length
    cam.data.dof.aperture_fstop = 2.4 if pour else 1.7
    card(scene, (-3,-2,4), (1.3,4), 170, (.92,.97,1), target)
    card(scene, (3,1,3.8), (.44,4), 240, (1,.84,.64), target)
    card(scene, (-2,3,2.1), (3,.55), 95, (.46,.82,1), target)
    card(scene, (1,-4,2.4), (.25,3), 46, (.91,.97,1), target)
    # Large coloured reflector with a dark edge and a bright vertical strip.
    wall = finish('Petrolej', (.042,.16,.21), .52)
    line = finish('Měď', (.86,.44,.17), .32, .45)
    slab(scene,'Pozadí',(0,4.5,2),(24,.05,12),wall)
    for i, x in enumerate([-3.8,-3.6,2.5,2.65]):
        slab(scene,'Odraz',(x,4.42,2),(.045 if i%2 else .09,.03,14),line)
    glass = finish('Sklo • 1,50', (.975,.994,1), .035, ior=1.5)
    jug = None
    if pour:
        card(scene, (0,3.8,1.9), (3.4,3.2), 145, (1,.94,.85), target)
        jug = vessel(scene, glass,.5,.5,1.3,.08,-.5)
        jug.location.z = 2.35
        tank = vessel(scene, glass,2.1,.75,.80,.045,.30)
        tank.location.z = .8
        slab(scene,'Stůl',(0,0,-.15),(16,12,.2),finish('Břidlice',(.12,.17,.19),.3))
    elif k == 0:
        slab(scene,'Sklo',(0,0,-.062),(8,7,.12),glass,.02)
        slab(scene,'Podklad',(0,0,-.18),(8,7,.1),wall)
        for i in range(-9,10):
            ob = slab(scene,'Ryska',(i*.42,0,-.128),(.011,8,.002),line)
            ob.rotation_euler.z = -.48
    elif k == 1:
        slab(scene,'Ocel',(0,0,-.052),(8,7,.1),finish('Ocel',(.41,.5,.56),.27,.91,grain=.0015))
    elif k == 2:
        slab(scene,'Vosk',(0,0,-.052),(8,7,.1),finish('Vosk',(.79,.42,.13),.44,grain=.003))
    else:
        slab(scene,'Spodní odraz',(0,0,-1.2),(12,12,.1),finish('Modř',(.012,.035,.055)))
    if k==5:
        liquid = finish('Olej • 1,47', (1,.83,.32), .055, ior=1.47)
    elif k==6:
        liquid = finish('Med • 1,49', (1,.55,.13), .065, ior=1.49)
    else:
        liquid = finish('Voda • 1,333', (.97,.997,1), .018, ior=1.333)
    return liquid, jug


def build(root, k, frames):
    scene = bpy.data.scenes.new(f'{k+1:02} • {names[k]}')
    bpy.context.window.scene = scene
    liquid, jug = studio(scene, k)
    scene.frame_start, scene.frame_end = 1, (81 if k<4 else 61)
    for n in frames:
        with np.load(root/'mesh'/f'{k}-{n}.npz') as mesh:
            v = mesh['v'] / (100 if k>=4 else 1)
            ob = geometry(scene, f'{names[k]} • {n:02}', v.tolist(), mesh['f'].tolist(), liquid)
        ob.data.polygons.foreach_set('use_smooth', np.ones(len(ob.data.polygons), dtype=bool))
        if jug:
            jug.rotation_euler.y = math.radians(min(110, max(0, (n/30-.1)*90)))
            jug.keyframe_insert('rotation_euler', index=1, frame=n+1)
        if len(frames)>1:
            for frame, hidden in ((n,True),(n+1,False),(n+2,True)):
                ob.hide_render = ob.hide_viewport = hidden
                ob.keyframe_insert('hide_render', frame=frame)
                ob.keyframe_insert('hide_viewport', frame=frame)
    scene.frame_set(frames[0]+1)
    return scene


def render(scene, path, width, height, samples):
    scene.render.resolution_x, scene.render.resolution_y = width, height
    scene.cycles.samples = samples
    scene.render.filepath = str(path)
    bpy.ops.render.render(write_still=True, scene=scene.name)


if __name__ == '__main__':
    args = sys.argv[sys.argv.index('--')+1:]
    root = Path(args[0]).resolve()
    bpy.ops.wm.read_factory_settings(use_empty=True)
    old = bpy.context.scene
    if args[1]=='preview':
        for pair in args[2:]:
            k, n = map(int, pair.split('-'))
            scene = build(root, k, [n])
            render(scene, root/f'{pair}.png', 640 if k==3 else 400,400,8)
    else:
        first, stop = (0,4) if args[1]=='Kapky' else (4,7)
        scenes = [build(root,k,range(81 if k<4 else 61)) for k in range(first,stop)]
        bpy.context.window.scene = scenes[0]
        bpy.data.scenes.remove(old)
        for sc in scenes:
            sc.frame_set(9 if first==0 else 43)
        for screen in bpy.data.screens:
            for area in screen.areas:
                if area.type == 'VIEW_3D':
                    area.spaces.active.region_3d.view_perspective = 'CAMERA'
                    area.spaces.active.overlay.show_overlays = False
                    area.spaces.active.shading.color_type = 'MATERIAL'
        bpy.ops.wm.save_as_mainfile(filepath=str(root/(args[1]+'.blend')),compress=True)
