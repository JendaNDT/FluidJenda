"""Append FluidJenda's 3D results to a copy of the v21 Blender comparison."""
from pathlib import Path
import sys
import bpy
import csv
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Blender'))
from snapshots import frame_mesh,attach

source,root = map(lambda x:Path(x).resolve(),sys.argv[sys.argv.index('--')+1:])
dest = root/'FluidJenda-Potok-3D.blend'
if dest==source:
    raise ValueError('The source must remain unchanged')
bpy.ops.wm.open_mainfile(filepath=str(source))
reference,flip = sorted(bpy.data.scenes,key=lambda s:s.name)
reference.use_fake_user = flip.use_fake_user = True
scene = reference.copy()
scene.name = '03 • FluidJenda 3D'
scene.use_fake_user = True
scene.render.filepath = '//Render/Castice-'
shared = next(o for o in reference.objects if o.name.startswith('Hladina')).active_material
scene.collection.children.unlink(bpy.data.collections['Výpočet • FluidJenda'])
col = bpy.data.collections.new('Výpočet • FluidJenda PBF')
scene.collection.children.link(col)
with (root/'particles.csv').open() as f:
    run = next(csv.DictReader(f))
scene['Částic'] = int(run['count'])
scene['Rozteč v metrech'] = float(run['spacing_m'])
scene['Iterace'] = int(run['iterations'])
for i in range(1,50):
    attach(col,frame_mesh(root/f'liquid-{i:02}.npz',f'PBF • {i:02}'),shared,i)
bpy.context.window.scene = scene
bpy.context.evaluated_depsgraph_get()
scene.frame_set(1)
scene.frame_set(18)
for i in range(1,50):
    ob = scene.objects[f'PBF • {i:02}']
    ob.hide_render = ob.hide_viewport = i!=18
bpy.context.view_layer.objects.active = scene.objects['PBF • 18']
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(dest),compress=True)

bpy.ops.wm.open_mainfile(filepath=str(dest))
if bpy.utils.blend_paths(absolute=True,packed=False):
    raise ValueError('External file dependency')
a,b,c = sorted(bpy.data.scenes,key=lambda s:s.name)
assert bpy.context.scene==c and a.camera==b.camera==c.camera and a.world==b.world==c.world
assert c.frame_current==18 and not c.objects['PBF • 18'].hide_render
with (root/'levels.csv').open() as f:
    rows = list(csv.DictReader(f))
assert len(rows)==49
probes = dict(inlet=(-.5,0),side=(0,-.4),exit=(.675,0),staff=(.59,.43))
for sc,prefix in ((a,None),(b,'FLIP'),(c,'PBF')):
    bpy.context.window.scene = sc
    bpy.context.evaluated_depsgraph_get()
    for i in range(1,50):
        sc.frame_set(i)
        bpy.context.view_layer.update()
        if not prefix:
            assert any(o.name.startswith('Hladina') and not o.hide_render for o in sc.objects)
            continue
        visible = [o for o in sc.objects if o.name.startswith(prefix) and not o.hide_render]
        assert len(visible)==1 and visible[0].name==f'{prefix} • {i:02}' and not visible[0].hide_viewport
        if sc==c:
            evaluated = visible[0].evaluated_get(bpy.context.evaluated_depsgraph_get())
            xyz = np.empty((len(evaluated.data.vertices),3),dtype=np.float32)
            evaluated.data.vertices.foreach_get('co',xyz.ravel())
            with np.load(root/f'liquid-{i:02}.npz',allow_pickle=False) as data:
                assert np.array_equal(xyz,data['xyz'])
            for name,(x,y) in probes.items():
                hit,v,_,_ = evaluated.ray_cast((x,y,1.08),(0,0,-1))
                assert hit and abs(v.z-float(rows[i-1][name+'_z_m']))<2.e-5,(i,name,v.z)
print('3 scenes, 49 frames each, 196 PBF surface readings OK')
