"""Bake the independent FLIP comparison and detach frame meshes from the cache."""
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import bpy
import numpy as np
from reach import root, scene, frames, args, bed, surface, step_x, high, low

def box(name, lo, hi):
    bpy.ops.mesh.primitive_cube_add(size=1, location=[(a+b)*.5 for a,b in zip(lo,hi)])
    ob = bpy.context.object
    ob.name = name
    ob.dimensions = [b-a for a,b in zip(lo,hi)]
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return ob

def fluid(ob, kind):
    md = ob.modifiers.new(kind,'FLUID')
    md.fluid_type = kind
    bpy.context.view_layer.update()
    return getattr(md,kind.lower()+'_settings')

res = int(args[1]) if len(args)>1 else 112
cache = root/('cache-%d' % res)
if cache.exists():
    raise RuntimeError(f'Choose a new output directory. Cache exists at {cache}')
terrain = surface('Bed', bed, -.25)
effect = fluid(terrain,'EFFECTOR')
effect.surface_distance = 0.
for left,right,h in [(-2,step_x,high),(step_x,2,low)]:
    source = box('Initial water', (left,-1,0.), (right,1,h))
    f = fluid(source,'FLOW')
    f.flow_type = 'LIQUID'
    f.flow_behavior = 'GEOMETRY'
    f.surface_distance = 0.
tank = box('FLIP',(-2,-1,-.12),(2,1,1.08))
d = fluid(tank,'DOMAIN')
d.domain_type = 'LIQUID'
d.resolution_max = res
d.simulation_method = 'FLIP'
d.flip_ratio = .94
d.timesteps_max = 12
d.timesteps_min = 2
d.cfl_condition = 2
d.use_mesh = True
d.mesh_scale = 2
d.mesh_particle_radius = 1.8
d.cache_type = 'ALL'
d.cache_directory = str(cache)
d.cache_frame_start = 1
d.cache_frame_end = frames
for side in ('front','back','right','left','top','bottom'):
    setattr(d,'use_collision_border_'+side,True)
bpy.context.view_layer.objects.active = tank
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(root/'setup.blend'),compress=True)
print('Baking', res, frames, flush=True)
if 'FINISHED' not in bpy.ops.fluid.bake_all():
    raise RuntimeError('Bake failed')
print('Baked',flush=True)
for k in range(1,frames+1):
    scene.frame_set(k)
    deps = bpy.context.evaluated_depsgraph_get()
    evaluated = tank.evaluated_get(deps)
    mesh = evaluated.to_mesh()
    points = np.empty((len(mesh.vertices),3),np.float32)
    mesh.vertices.foreach_get('co',points.ravel())
    matrix = np.array(evaluated.matrix_world)
    points = (points @ matrix[:3,:3].T + matrix[:3,3]).astype('f')
    mesh.calc_loop_triangles()
    faces = np.empty((len(mesh.loop_triangles),3),np.int32)
    mesh.loop_triangles.foreach_get('vertices',faces.ravel())
    evaluated.to_mesh_clear()
    assert len(points)>200 and len(faces)>200 and np.isfinite(points).all()
    np.savez_compressed(root/f'flip-{k:02}.npz',xyz=points,tri=faces)
    print(k, len(points), np.round(points.min(0),3), np.round(points.max(0),3), flush=True)
