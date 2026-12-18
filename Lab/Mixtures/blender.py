"""Cycles reference blocks with matching optical coefficients from MixtureLab."""
from pathlib import Path
import csv
import sys
import bpy
from mathutils import Vector

root = Path(sys.argv[-1]).resolve()
with (root/'optics.csv').open() as file:
    rows = {r.pop('name'): r for r in csv.DictReader(file)}

bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = 'CYCLES'
scene.cycles.samples = 24
scene.cycles.use_denoising = True
scene.cycles.transmission_bounces = 10
scene.cycles.max_bounces = 14
scene.render.resolution_x, scene.render.resolution_y = 1920, 490
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.world = bpy.data.worlds.new('Studio')
scene.world.color = (.42, .51, .65)
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'


def material(name, rgb):
    mat = bpy.data.materials.new(name)
    mat.diffuse_color = (*rgb, 1)
    return mat


def fluid(key, boundary='air'):
    r = rows[key]
    m = material(key+' / '+boundary, (.9, .8, .6))
    m.use_nodes = True
    nodes, link = m.node_tree.nodes, m.node_tree.links.new
    nodes.clear()

    def node(kind, x, y):
        obj = nodes.new('ShaderNode'+kind)
        obj.location = (x, y)
        return obj

    output = node('OutputMaterial', 400, 0)
    if boundary == 'skip':
        glass = node('BsdfTransparent', 0, 300)
    else:
        glass = node('BsdfGlass', 0, 300)
        glass.inputs['Roughness'].default_value = .012
        glass.inputs['IOR'].default_value = float(r['index'])/float(rows.get(boundary, {'index': 1})['index'])
    # Approximate direct illumination through the blocks without shadow caustics.
    path = node('LightPath', -580, 650)
    shadow = node('BsdfTransparent', -260, 410)
    mix = node('MixShader', 230, 420)
    link(path.outputs['Is Shadow Ray'], mix.inputs[0])
    link(glass.outputs[0], mix.inputs[1])
    link(shadow.outputs[0], mix.inputs[2])
    link(mix.outputs[0], output.inputs['Surface'])
    add = node('AddShader', 50, -70)
    for i, (prefix, shader) in enumerate([('abs', 'Absorption'), ('scat', 'Scatter')]):
        v = node('Volume'+shader, -300, -230*i)
        k = [float(r[prefix+'_'+c]) for c in 'rgb']
        scale = max(k)
        v.inputs['Density'].default_value = scale
        v.inputs['Color'].default_value = (*[(x/scale if i else 1-x/scale) for x in k], 1)
        link(v.outputs[0], add.inputs[i])
    link(add.outputs[0], output.inputs['Volume'])
    return m


def box(name, pos, size, mat):
    bpy.ops.mesh.primitive_cube_add(size=1, location=pos)
    obj = bpy.context.object
    obj.name = name
    obj.dimensions = size
    obj.data.materials.append(mat)
    return obj


def layer(key, x, lo, hi, boundary=None):
    obj = box(key, (x, 0, (lo+hi)/2), (.1, .1, hi-lo), fluid(key))
    if boundary:
        obj.data.materials.append(fluid(key, boundary))
        for face in obj.data.polygons:
            if face.normal.z * (1 if boundary == 'oil' else -1) > .9:
                face.material_index = 1


ink = material('Graphite', (.012, .038, .064))
ivory = material('Porcelain', (.94, .94, .91))
orange = material('Signal', (.95, .084, .017))
box('Bench', (0, 0, -.011), (4, 4, .01), material('Slate', (.076, .13, .18)))
for i, key in enumerate(['water', 'oil', 'layers', 'c10', 'c25', 'c50']):
    x = (i-2.5)*.117
    tile = box('Tile', (x, 0, -.003), (.107, .107, .006), ivory)
    edge = tile.modifiers.new('Rim', 'BEVEL')
    edge.width = .018
    edge.segments = 4
    for j in range(9):
        box('Rule', (x+.01*(j-4), 0, .00008), (.00065, .098, .0001), ink)
    if key == 'layers':
        # Relative IOR at a single interface. Tiny separation for ray offsets.
        layer('water', x, 0, .05, 'oil')
        layer('oil', x, .05001, .07, 'skip')
    else:
        layer(key, x, 0, .07)
    a, b = Vector((x-.031, -.013, .004)), Vector((x+.036, .01, .122))
    for k in range(14):
        bpy.ops.mesh.primitive_cylinder_add(vertices=48, radius=.0046, depth=(b-a).length/14,
                                          location=a.lerp(b, (k+.5)/14))
        ob = bpy.context.object
        ob.name = 'Probe'
        ob.rotation_euler = (b-a).to_track_quat('Z', 'Y').to_euler()
        ob.data.materials.append(orange if k >= 12 else (ivory if k%2 else ink))


def aim(obj, point):
    obj.rotation_euler = (Vector(point)-obj.location).to_track_quat('-Z', 'Y').to_euler()


bpy.ops.object.camera_add(location=(0, -1.32, .68))
scene.camera = bpy.context.object
aim(scene.camera, (0, 0, .047))
scene.camera.data.type = 'ORTHO'
scene.camera.data.ortho_scale = .72
for pos, energy, size in [((-.3, -.36, .65), 10, .42), ((.25, .24, .45), 7, .28)]:
    bpy.ops.object.light_add(type='AREA', location=pos)
    light = bpy.context.object
    light.data.energy = energy
    light.data.size = size
    aim(light, (0, 0, 0))
scene.render.filepath = '//optika.png'
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Smesi.blend'), compress=True)
bpy.ops.render.render(write_still=True)
