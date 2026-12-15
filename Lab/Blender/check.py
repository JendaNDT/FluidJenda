"""Reopen the delivered scene, compare native geometry and round-trip both exports."""
import csv
import json
from pathlib import Path
import sys

import bpy
import numpy as np
from mathutils import Vector

root = Path(sys.argv[sys.argv.index('--')+1]).resolve()

def check(condition, name):
    if not condition:
        raise ValueError(name)

def points(mesh):
    a = np.empty((len(mesh.vertices),3),np.float32)
    mesh.vertices.foreach_get('co',a.ravel())
    check(np.isfinite(a).all(),'non-finite coordinate')
    return a

def sample(obj,x,y):
    hit,pos,_,_ = obj.ray_cast(Vector((x,y,1.08)),Vector((0,0,-1)))
    check(hit, (obj.name,x,y,'ray miss'))
    return pos.z

def signature(vertices):
    return np.concatenate([[len(vertices)],vertices.min(0),vertices.max(0),
                           vertices.mean(0,dtype=np.float64),
                           np.square(vertices).mean(0,dtype=np.float64)])

bpy.ops.wm.open_mainfile(filepath=str(root/'FluidJenda-Potok.blend'),load_ui=False)
check(not bpy.utils.blend_paths(absolute=True,packed=False),'external assets')
a,b = sorted(bpy.data.scenes,key=lambda s:s.name)
check(a.camera==b.camera and a.world==b.world,'camera or world mismatch')
check(a.camera.type=='CAMERA' and a.camera.data.lens>0,'missing lens')
def matrix(obj):
    return [list(row) for row in obj.matrix_world]
shot = {
    'coordinates': 'Blender metres, Z up, flow along +X. Matrices are local to world, row-major.',
    'resolution': [a.render.resolution_x,a.render.resolution_y],
    'fps': a.render.fps,
    'active_camera': a.camera.name,
    'cameras': {o.name:{'matrix':matrix(o),'lens_mm':o.data.lens,'sensor_width_mm':o.data.sensor_width,
                         'type':o.data.type,'ortho_scale_m':o.data.ortho_scale}
                for o in a.objects if o.type=='CAMERA'},
    'lights': {o.name:{'matrix':matrix(o),'type':o.data.type,'color_linear':list(o.data.color),
                        'blender_energy':o.data.energy,'size_m':getattr(o.data,'size',None),
                        'angle_rad':getattr(o.data,'angle',None)} for o in a.objects if o.type=='LIGHT'},
    'world': a.world.name, 'exposure': a.view_settings.exposure, 'ior': 1.333,
}
(root/'shot.json').write_text(json.dumps(shot,indent=2,ensure_ascii=False)+'\n',encoding='utf-8')
check(a.frame_end==b.frame_end==49 and a.render.fps==b.render.fps==24,'timing')
check(a.objects.get('Dno, břehy a balvan • reliéf FJ')==b.objects.get('Dno, břehy a balvan • reliéf FJ'),'ground')
check([o.name for o in b.objects if o.name.startswith('FLIP') and not o.hide_render]==['FLIP • 18'],'startup')
shape = next(o for o in a.objects if o.name.startswith('Hladina'))
coords = [(-.5,0.),(0.,-.4),(.675,0.),(.59,.43)]
traces = {k:[] for k in ('FJ','FLIP')}
sigs = {k:[] for k in traces}
with (root/'brook.txt').open() as f:
    nx,ny = map(int,f.readline().split()[:2])
    raw = np.fromstring(f.read(),sep=' ').reshape(-1,nx*ny)
for key,sc in zip(('FJ','FLIP'),(a,b)):
    bpy.context.window.scene = sc
    bpy.context.evaluated_depsgraph_get()
    sc.frame_set(sc.frame_current)
    for k in range(1,50):
        sc.frame_set(k)
        bpy.context.view_layer.update()
        if key=='FJ':
            actual = shape
        else:
            visible = [o for o in sc.objects if o.name.startswith('FLIP') and not o.hide_render]
            check(len(visible)==1 and not visible[0].hide_viewport and visible[0].name==f'FLIP • {k:02}',(k,'visibility'))
            actual = visible[0]
        check(actual.active_material==shape.active_material,'water material')
        ev = actual.evaluated_get(bpy.context.evaluated_depsgraph_get())
        xyz = points(ev.data)
        if key=='FJ':
            expected = raw[0]+np.where(raw[k]>1.e-5,raw[k],-.006)
            check(np.max(np.abs(xyz[:nx*ny,2]-expected))<1.e-5,(k,'shape keys'))
        else:
            with np.load(root/f'flip-{k:02}.npz',allow_pickle=False) as archive:
                check(np.array_equal(archive['xyz'],xyz),(k,'FLIP vertices'))
        sigs[key].append(signature(xyz))
        traces[key].append([sample(ev,*coord) for coord in coords])
    check(np.ptp(np.array(traces[key])[:,2])>.025,key+' static wave')
with (root/'levels.csv').open('w',newline='') as f:
    w = csv.writer(f,lineterminator='\n')
    w.writerow(['frame','FJ_s']+[f'{key}_{probe}_z_m' for key in traces
                              for probe in ('inlet','side','exit','staff')])
    for i,(l,r) in enumerate(zip(*traces.values())):
        w.writerow([i+1,round(i/24,6)]+[round(n,6) for n in l+r])
print('All 98 native frames OK',flush=True)

for key in traces:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    sc = bpy.context.scene
    sc.render.fps = 24
    bpy.ops.wm.alembic_import(filepath=str(root/f'Voda-{key}.abc'),as_background_job=False)
    tracks = [o for o in sc.objects if o.type=='MESH']
    check(len(tracks)==1,'single Alembic stream')
    track = tracks[0]
    for k in range(1,50):
        sc.frame_set(k)
        ev = track.evaluated_get(bpy.context.evaluated_depsgraph_get())
        sig = signature(points(ev.data))
        check(np.allclose(sig,sigs[key][k-1],rtol=0,atol=.00002),(key,k,sig,sigs[key][k-1]))
    print('Alembic',key,'OK',flush=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(root/'Potok.glb'))
meshes = [o for o in bpy.context.scene.objects if o.type=='MESH']
check(len(meshes)==8,'asset count')
terrain = next(m for m in meshes if m.name.startswith('Dno'))
check(np.allclose(terrain.dimensions[:2],[3.975,1.975],atol=.0001),'metres')
for m in meshes:
    points(m.data)
    check(len(m.data.polygons)>0,'missing triangles')
print('GLB OK',len(meshes),'meshes,',sum(len(o.data.polygons) for o in meshes),'triangles')
