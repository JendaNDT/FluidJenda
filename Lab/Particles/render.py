"""Render PBF through the unchanged v21 camera and lights."""
from pathlib import Path
import bpy
import sys
root = Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'FluidJenda-Potok-3D.blend'),load_ui=False)
s = bpy.data.scenes['03 • FluidJenda 3D']
bpy.context.window.scene = s
bpy.context.evaluated_depsgraph_get()
s.frame_set(18)
s.render.filepath = str(root/'Potok-PBF.png')
s.cycles.samples = 12
s.render.resolution_percentage = 75
bpy.ops.render.render(write_still=True,scene=s.name)
s.render.resolution_percentage = 34
s.cycles.samples = 3
s.cycles.max_bounces = 4
s.cycles.diffuse_bounces = 1
s.cycles.glossy_bounces = 2
s.render.use_persistent_data = True
s.render.filepath = str(root/'PBF'/'f')
s.render.use_overwrite = False
bpy.ops.render.render(animation=True,scene=s.name)
