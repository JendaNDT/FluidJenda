"""Render both shot variants from the standalone file."""
import sys
from pathlib import Path
import bpy

args = sys.argv[sys.argv.index('--')+1:]
root = Path(args[0]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'FluidJenda-Potok.blend'),load_ui=False)
assert len(bpy.data.scenes)==2
pct = int(args[1]) if len(args)>1 else 80
samples = int(args[2]) if len(args)>2 else 20
for key,sc in zip(('FJ','FLIP'),sorted(bpy.data.scenes,key=lambda s:s.name)):
    bpy.context.window.scene = sc
    bpy.context.evaluated_depsgraph_get()
    sc.frame_set(1)
    sc.frame_set(18)
    sc.render.resolution_percentage = pct
    sc.cycles.samples = samples
    sc.render.filepath = str(root/f'Potok-{key}.png')
    print(sc.name,sc.camera.name,[o.name for o in sc.objects if not o.hide_render and o.name.startswith('FLIP')])
    bpy.ops.render.render(write_still=True,scene=sc.name)
