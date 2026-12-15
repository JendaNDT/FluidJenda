"""Generate real Cycles frames at phone preview resolution. No image interpolation."""
import sys
from pathlib import Path
import bpy

args = sys.argv[sys.argv.index('--')+1:]
root = Path(args[0]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'FluidJenda-Potok.blend'),load_ui=False)
assert len(bpy.data.scenes)==2
for key,sc in zip(('FJ','FLIP'),sorted(bpy.data.scenes,key=lambda s:s.name)):
    bpy.context.window.scene = sc
    bpy.context.evaluated_depsgraph_get()
    sc.frame_set(1)
    sc.frame_set(1)
    sc.render.resolution_percentage = 34
    sc.cycles.samples = 3
    sc.cycles.max_bounces = 4
    sc.cycles.diffuse_bounces = 1
    sc.cycles.glossy_bounces = 2
    sc.render.use_persistent_data = True
    sc.render.filepath = str(root/key/'f')
    sc.render.use_overwrite = False
    bpy.ops.render.render(animation=True,scene=sc.name)
