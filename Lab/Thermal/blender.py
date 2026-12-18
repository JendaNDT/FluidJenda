"""Three time offsets of the same measured winter cycle. Metres, 10 fps."""
import csv
from pathlib import Path
import sys
import bpy
from mathutils import Vector

root = Path(sys.argv[-1]).resolve()
with (root/'winter20/series.csv').open() as stream:
    samples = list(csv.DictReader(stream))
assert len(samples) == 601
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 18
scene.cycles.use_denoising = True
scene.render.resolution_x = 1500
scene.render.resolution_y = 500
scene.render.resolution_percentage = 100
scene.render.fps = 10
scene.frame_end = 301
scene.world = bpy.data.worlds.new('Studio')
scene.world.color = (.28, .4, .55)
scene.view_settings.look = 'AgX - Medium High Contrast'


def material(name, color, rough=.35, transmission=0, ior=1.45, metal=0, frost=False):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    nodes = m.node_tree.nodes
    surface = nodes.get('Principled BSDF')
    surface.inputs['Base Color'].default_value = (*color, 1)
    surface.inputs['Transmission Weight'].default_value = transmission
    surface.inputs['Metallic'].default_value = metal
    surface.inputs['Roughness'].default_value = rough
    surface.inputs['IOR'].default_value = ior
    if frost:
        noise = nodes.new('ShaderNodeTexNoise')
        noise.location = (-610, 0)
        noise.inputs['Scale'].default_value = 22
        noise.inputs['Detail'].default_value = 5
        bump = nodes.new('ShaderNodeBump')
        bump.location = (-320, 0)
        bump.inputs['Strength'].default_value = .27
        bump.inputs['Distance'].default_value = .00055
        m.node_tree.links.new(noise.outputs['Fac'], bump.inputs['Height'])
        m.node_tree.links.new(bump.outputs[0], surface.inputs['Normal'])
    return m


def box(name, pos, dimensions, mat, radius=0):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(mat)
    if radius:
        bevel = obj.modifiers.new('Edge', 'BEVEL')
        bevel.width = radius
        bevel.segments = 4
    return obj


bench = material('Slate', (.018, .035, .06))
rim = material('Machined aluminium', (.37, .53, .65), .22, metal=.75)
blue = material('Glaze', (.028, .21, .29))
white = material('Porcelain', (.87, .96, 1))
marker = material('Copper', (1, .32, .055), .23, metal=.35)
ice = material('Frosted ice', (.65, .9, 1), .25, .26, 1.31, frost=True)
water = material('Water', (.045, .48, .62), .055, .68, 1.333)
box('Bench', (0, 0, -.014), (2, 2, .01), bench)
for n in range(3):
    x = (n-1)*.121
    box('Base', (x, 0, -.0045), (.114, .114, .009), rim, .002)
    box('Tile', (x, 0, -.00028), (.105, .105, .0005), blue, .0002)
    for i in range(-4, 5):
        box('Grid X', (x+i*.01, 0, -.00002), (.00028, .098, .00002), white)
        box('Grid Y', (x, i*.01, -.00002), (.098, .00028, .00002), white)
    for side in (-1, 1):
        box('Side', (x+side*.051, 0, .006), (.002, .104, .012), rim, .00045)
    box('Back', (x, .051, .006), (.1, .002, .012), rim, .00045)
    for i in range(21):
        box('Scale', (x+.005*(i-10), -.054, .00008),
            (.00035, .005 if i%2==0 else .002, .00015), marker if i%2==0 else white)
    for phase in ('Water', 'Ice'):
        obj = box(phase+' +'+str(n*15)+'s', (x, 0, 0), (.1, .1, .01),
                  ice if phase=='Ice' else water, .00045)
        for frame in range(301):
            row = samples[frame+150*n]
            z = float(row['level_mm'])*.001
            frozen = float(row['ice_mm'])*.001
            depth = frozen if phase=='Ice' else z-frozen
            obj.scale.z = max(depth/.01, .00001)
            obj.location.z = z-frozen/2 if phase=='Ice' else depth/2
            obj.hide_render = obj.hide_viewport = depth<1e-10
            for prop in ['scale', 'location', 'hide_render', 'hide_viewport']:
                obj.keyframe_insert(data_path=prop, frame=frame+1)
        for curve in obj.animation_data.action.fcurves:
            for key in curve.keyframe_points:
                key.interpolation = 'CONSTANT'


def aim(obj):
    obj.rotation_euler = (Vector((0, 0, .002))-obj.location).to_track_quat('-Z', 'Y').to_euler()


bpy.ops.object.camera_add(location=(.03, -.65, .44))
scene.camera = bpy.context.object
scene.camera.data.type = 'ORTHO'
scene.camera.data.ortho_scale = .396
aim(scene.camera)
for pos, power, size in [((-.16, -.25, .32), 3, .26), ((.12, .23, .31), 4, .18)]:
    bpy.ops.object.light_add(type='AREA', location=pos)
    lamp = bpy.context.object
    lamp.data.energy = power
    lamp.data.size = size
    aim(lamp)
scene.frame_set(1)
scene.render.filepath = '//led.png'
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Teplo.blend'), compress=True)
bpy.ops.render.render(write_still=True)
