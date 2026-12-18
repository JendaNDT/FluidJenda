"""Reopen the delivered .blend, check every frame, then render the requested views."""
import bpy
import csv
from pathlib import Path
import math
import sys
import numpy as np

sys.path.insert(0, str(Path(__file__).parent))
from studio import render, names

root, title, mode = sys.argv[sys.argv.index('--')+1:]
root = Path(root).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/(title+'.blend')), load_ui=False, use_scripts=False)
with (root/'surface.csv').open() as stream:
    samples = {(int(r['scene']), int(r['frame'])): r for r in csv.DictReader(stream)}
if mode not in ('check','stills','film'):
    raise ValueError(mode)
folder = root/mode
folder.mkdir(exist_ok=True)
keys = range(4) if title=='Kapky' else range(4,7)
assert len(bpy.data.scenes)==len(keys)
for k in keys:
    scene = bpy.data.scenes[f'{k+1:02} • {names[k]}']
    bpy.context.window.scene = scene
    objects = [ob for ob in scene.objects if ob.name.startswith(names[k]+' • ')]
    assert len(objects)==scene.frame_end
    for n in range(scene.frame_end):
        path = folder/f'{k}-{n}.png'
        if mode=='stills' and n!=(80 if k<3 else 2 if k==3 else 42):
            continue
        if mode=='film' and n%(4 if k<3 else 2) and (k,n)!=(3,1):
            continue
        scene.frame_set(n+1)
        deps = bpy.context.evaluated_depsgraph_get()
        deps.update()
        visible = [ob.evaluated_get(deps) for ob in objects if not ob.evaluated_get(deps).hide_render]
        assert len(visible)==1 and visible[0].name==f'{names[k]} • {n:02}', (k,n,bpy.context.scene.name, [ob.name for ob in visible])
        assert not visible[0].hide_viewport
        if k>=4:
            jug = next(ob for ob in scene.objects if ob.name.startswith('Nádoba') and ob.location.z>2)
            assert abs(math.degrees(jug.evaluated_get(deps).rotation_euler.y)-float(samples[k,n]['angle_deg']))<.0001
        if mode=='check':
            mesh = visible[0].data
            v = np.empty((len(mesh.vertices),3), dtype='f')
            mesh.vertices.foreach_get('co', v.ravel())
            with np.load(root/'mesh'/f'{k}-{n}.npz') as raw:
                assert np.array_equal(v, raw['v']/(100 if k>=4 else 1))
            continue
        if path.exists():
            continue
        h, samples_per_pixel = (400,8) if mode=='stills' else (288,3)
        render(scene, path, int(h*1.6) if k==3 else h, h, samples_per_pixel)
    print('OK',scene.name,mode,flush=True)
