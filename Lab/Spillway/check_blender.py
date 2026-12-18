"""Reopen the delivered blend, then compare baked mesh centres with the CSV."""
import bpy
import csv
from pathlib import Path
import sys
import numpy as np

root=Path(sys.argv[sys.argv.index('--')+1])
scene=bpy.context.scene
assert scene.frame_end==181 and scene.render.fps==30 and len([o for o in scene.objects if o.type=='CAMERA'])==2
with (root/'0'/'points.csv').open() as stream:
    samples=list(csv.DictReader(stream))
peak=0.
for n in (0,15,30,44,55,80,150,180):
    scene.frame_set(n+1)
    deps=bpy.context.evaluated_depsgraph_get()
    for kind,name in [('w','Proud'),('s','Tříšť'),('a','Bubliny')]:
        obj=scene.objects[name].evaluated_get(deps)
        vertices=obj.data.vertices
        coords=np.empty(len(vertices)*3,dtype=np.float32)
        vertices.foreach_get('co',coords)
        measured=coords.reshape(-1,42,3).mean(axis=1)
        expected=np.zeros_like(measured)
        points=[[float(r[k]) for k in ('x','y','z')] for r in samples if r['kind']==kind and int(r['frame'])==n]
        if points: expected[:len(points)]=points
        peak=max(peak,float(np.max(np.abs(measured-expected))))
assert peak<1.e-6,peak
print('Baked XYZ OK, maximum difference (m)',peak)
