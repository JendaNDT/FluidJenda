"""Matched Cycles renders with and without shadow caustics from the same water surface."""
import bpy
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
from studio import build, slab, finish, obj, look, render

root = Path(sys.argv[-1]).resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
old = bpy.context.scene
scene = build(root,3,[0])
bpy.data.scenes.remove(old)
scene.name = 'Optika'
scene.frame_end = 1
for ob in scene.objects:
    if ob.name.startswith(('Pozadí','Odraz')):
        ob.hide_render = True
    if ob.type=='LIGHT':
        ob.data.energy *= .08
    if ob.name.startswith('Spojení'):
        ob.cycles.is_caustics_caster = True
        ob.data.materials[0].node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value = 0.
plate = slab(scene,'Matná plocha',(0,0,.62),(12,12,.1),finish('Keramika',(.34,.52,.62),.65))
plate.cycles.is_caustics_receiver = True
sun = obj(scene,'Směrové světlo',bpy.data.lights.new('Zdroj','SUN'))
sun.location = (0,3.7,4.9)
look(sun,(0,0,1.25))
sun.data.energy = 6.
sun.data.angle = .075
sun.data.cycles.is_caustics_light = True
cam = scene.camera
cam.location = (0,-3,6.6)
look(cam,(0,-.32,1.))
cam.data.lens = 82
cam.data.dof.use_dof = False
scene.cycles.caustics_refractive = True
scene.cycles.sample_clamp_indirect = 20.
scene.render.resolution_x, scene.render.resolution_y = 1200,750
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        area.spaces.active.region_3d.view_perspective = 'CAMERA'
        area.spaces.active.overlay.show_overlays = False
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Optika.blend'),compress=True)
for on in (True,False):
    sun.data.cycles.is_caustics_light = on
    render(scene,root/('S-kaustikou.png' if on else 'Bez-kaustiky.png'),448,280,7)
