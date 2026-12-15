"""Build the portable shot. The deliverable contains no executable scripts or caches."""
from pathlib import Path
import sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
import numpy as np
from mathutils import Vector
from reach import root, scene, frames, fps, nx, ny, args, bed, depths, obj, surface
from materials import water, stone, sky, mat, gneiss
from shore import populate, staff, shade, margins

TEST = 'draft' in args
HERO = 18
scene.name = '01 • FluidJenda'
scene.world = sky()
scene.render.engine = 'CYCLES'
scene.cycles.samples = 48
scene.cycles.use_denoising = True
scene.cycles.max_bounces = 7
scene.cycles.transmission_bounces = 5
scene.cycles.sample_clamp_indirect = 4
scene.render.resolution_x = 1600
scene.render.resolution_y = 1000
scene.render.resolution_percentage = 100
scene.render.image_settings.file_format = 'PNG'
scene.render.image_settings.color_mode = 'RGB'
scene.view_settings.view_transform = 'AgX'
scene.view_settings.look = 'AgX - Medium High Contrast'
scene.view_settings.exposure = -.36
scene.render.filepath = '//Render/FluidJenda-'
bpy.context.preferences.filepaths.save_version = 0

def group(sc, name):
    col = bpy.data.collections.new(name)
    sc.collection.children.link(col)
    return col

land = group(scene,'Koryto • metry')
dressing = group(scene,'Břeh a štěrk • vizuální detaily')
rig = group(scene,'Kamera a světlo • společné')
ground = shade(surface('Dno, břehy a balvan • reliéf FJ',bed,-.22,land))
ground.data.materials.append(stone('Koryto • pískovec',(.315,.199,.105)))
ground.data.materials.append(gneiss())
ground.data.materials.append(stone('Břeh • mech',(.112,.097,.038),True))
for p in ground.data.polygons:
    if p.center.z > .044:
        p.material_index = 1 if abs(p.center.y)<.48 else 2
staff(land)
populate(dressing)
margins(dressing)
target = Vector((0,.055,.23))

def point(ob, at):
    ob.rotation_euler = (Vector(at)-ob.location).to_track_quat('-Z','Y').to_euler()

def camera(name, pos, at, lens):
    ca = bpy.data.cameras.new(name)
    ob = bpy.data.objects.new(name, ca)
    rig.objects.link(ob)
    ob.location = pos
    point(ob,at)
    ca.lens = lens
    ca.clip_start = .01
    ca.clip_end = 200
    ca.passepartout_alpha = 1
    return ob

scene.camera = camera('Kamera • Potok', (1.46,-2.68,2.35),target,58)
camera('Kamera • Profil',(.53,-1.47,.74),(.04,.04,.245),42)
plan = camera('Kamera • Půdorys',(0,0,6),(0,0,0),50)
plan.data.type = 'ORTHO'
plan.data.ortho_scale = 4.4

def light(name, kind, position, color, watts, extent):
    data = bpy.data.lights.new(name,kind)
    data.energy = watts
    data.color = color
    if kind=='SUN':
        data.angle = extent
    else:
        data.shape = 'DISK'
        data.size = extent
    ob = bpy.data.objects.new(name,data)
    rig.objects.link(ob)
    ob.location = position
    point(ob,target)

light('Slunce • od západu','SUN',(-3,1.3,4),(1,.81,.56),5.4,.065)
light('Odlesk • obloha nad tokem','AREA',(-1.6,2.65,2.4),(.73,.88,1),76,1.28)
fluid = water()

def waterline(depth):
    # Sink unfilled points below the collision bed, avoiding coincident surfaces.
    return (bed+np.where(depth>1.e-5,depth,-.006)).ravel()

def build_swe():
    col = group(scene,'Výpočet • FluidJenda')
    body = shade(surface('Hladina • 49 vzorků FJ',waterline(depths[0]).reshape(ny,nx),-.083,col))
    body.data.materials.append(fluid)
    initial = body.shape_key_add(name='01 • Výchozí stav')
    # Absolute keys are evenly spaced at ten units in Blender.
    keys = body.data.shape_keys
    keys.use_relative = False
    initial.interpolation = 'KEY_LINEAR'
    co = np.empty((len(initial.data),3),np.float32)
    initial.data.foreach_get('co',co.ravel())
    for k in range(1,frames):
        key = body.shape_key_add(name=f'{k+1:02} • {k/fps:.3f} s',from_mix=False)
        key.interpolation = 'KEY_LINEAR'
        co[:nx*ny,2] = waterline(depths[k])
        key.data.foreach_set('co',co.ravel())
    for k in range(frames):
        keys.eval_time = keys.key_blocks[k].frame
        keys.keyframe_insert('eval_time',frame=k+1)
    body['Zdroj'] = 'FluidJendaCore • 160 × 80 • 2,5 cm'
    body['Počáteční objem [m³]'] = depths[0].sum()*(4/nx)**2
    return body

def configure(sc):
    sc['Zkouška'] = 'Uzavřené koryto 4 × 2 m. Vlna postupuje ve směru +X.'
    for frame, title in [(1,'Start'),(13,'U kamene'),(18,'Detail'),(31,'Za kamenem'),(49,'Konec')]:
        sc.timeline_markers.new(title,frame=frame)
    sc.frame_set(HERO)

def preview(sc,name):
    sc.render.resolution_percentage = 50
    sc.cycles.samples = 6
    sc.render.filepath = str(root/name)
    bpy.ops.render.render(scene=sc.name,write_still=True)

def export():
    # Only ordinary mesh assets are exported. No shader baking or rig duplication.
    bpy.ops.object.select_all(action='DESELECT')
    chosen = [*land.objects,*dressing.objects]
    original, proxies = {},{}
    for ob in chosen:
        ob.select_set(True)
        for slot in ob.material_slots:
            old = slot.material
            original[ob.name,slot.name] = old
            if old.name not in proxies:
                proxies[old.name] = mat(old.name+' • GLB',old.diffuse_color[:3])
            slot.material = proxies[old.name]
    result = bpy.ops.export_scene.gltf(
        filepath=str(root/'Potok.glb'),export_format='GLB',use_selection=True,
        export_animations=False,export_cameras=False,export_yup=True)
    if 'FINISHED' not in result:
        raise RuntimeError('GLB export failed')
    for ob in chosen:
        for slot in ob.material_slots:
            slot.material = original[ob.name,slot.name.removesuffix(' • GLB')]
    for m in proxies.values():
        bpy.data.materials.remove(m)
    bpy.ops.object.select_all(action='DESELECT')

def layout():
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == 'VIEW_3D':
                space = area.spaces.active
                space.overlay.show_overlays = False
                space.shading.type = 'SOLID'
                space.shading.color_type = 'MATERIAL'
                space.shading.show_cavity = True
                space.shading.cavity_type = 'SCREEN'
                space.region_3d.view_perspective = 'CAMERA'
                space.region_3d.view_camera_zoom = 11
                space.clip_start = .01
                space.region_3d.view_distance = 3.6

body = build_swe()
configure(scene)
if TEST:
    preview(scene,'draft.png')
else:
    export()
    from flip import add_comparison
    b = add_comparison(scene, fluid)
    bpy.context.window.scene = b
    bpy.context.evaluated_depsgraph_get()
    b.frame_set(1)
    configure(b)
    b.frame_set(HERO)
    # Persist an immediately visible frame even before Blender evaluates an inactive scene.
    for i in range(1,frames+1):
        water_obj = b.objects[f"FLIP • {i:02}"]
        water_obj.hide_render = water_obj.hide_viewport = i!=HERO
    assert [o.name for o in b.objects if o.name.startswith("FLIP") and not o.hide_render] == [f"FLIP • {HERO:02}"]
    layout()
    bpy.context.window.scene = scene
    scene.frame_set(HERO)
    bpy.context.view_layer.objects.active = body
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'FluidJenda-Potok.blend'),compress=True)
