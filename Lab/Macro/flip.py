"""Independent water pour with Blender Mantaflow. Run in an empty cache folder."""
import bpy
import csv
from pathlib import Path
import numpy as np
import sys
import math
sys.path.insert(0, str(Path(__file__).parent))
from studio import vessel


def fluid(ob, mode):
    mod = ob.modifiers.new(mode, 'FLUID')
    mod.fluid_type = mode
    bpy.context.view_layer.update()
    return getattr(mod,mode.lower()+'_settings')


def box(lo, hi):
    bpy.ops.mesh.primitive_cube_add(size=1, location=[(a+b)/2 for a,b in zip(lo,hi)])
    ob = bpy.context.object
    ob.dimensions = [b-a for a,b in zip(lo,hi)]
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return ob


def volumes(v, f, height):
    # Signed area in XY times mean height. Integrate min(z-height, 0)
    # exactly by subtracting the similar triangle above/below the cut.
    a,b,c = v[f].transpose(1,0,2)
    area = np.cross(b-a,c-a)[:,2]*.5
    l,m,h = np.sort(v[f,2]-height,axis=1).T
    mean = (l+m+h)/3
    part = np.minimum(mean,0.)
    i = (l<0) & (m>=0)
    part[i] = l[i]**3 / (3*(m[i]-l[i])*(h[i]-l[i]))
    i = (m<0) & (h>0)
    part[i] = mean[i]-h[i]**3 / (3*(h[i]-m[i])*(h[i]-l[i]))
    return abs(area@mean)*1e6, abs(area@part)*1e6


root, resolution = sys.argv[sys.argv.index('--')+1:]
root = Path(root).resolve()
cache = root/('flip-'+resolution)
if cache.exists():
    raise RuntimeError(f'Use a fresh cache path. Already exists: {cache}')
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.fps = 30
scene.frame_end = 21
jug = vessel(scene, bpy.data.materials.new('Glass'),.05,.05,.13,.021,-.05)
jug.modifiers.clear()
jug.location.z = .235
for n in range(scene.frame_end):
    jug.rotation_euler.y = math.radians(min(110, max(0, 3*n-9)))
    jug.keyframe_insert('rotation_euler', index=1, frame=n+1)
for point in jug.animation_data.action.fcurves[0].keyframe_points:
    point.interpolation = 'LINEAR'
scene.frame_set(1)
obstacle = fluid(jug,'EFFECTOR')
obstacle.surface_distance = 0.
obstacle.subframes = 2
# Leave a gap to avoid intersecting voxelized walls at initialization.
water = box((-.09,-.04,.115),(-.01,.04,.1775))
source = fluid(water,'FLOW')
source.flow_type, source.flow_behavior = 'LIQUID', 'GEOMETRY'
source.surface_distance = 0.
tank = box((-.18,-.075,0),(.24,.075,.44))
d = fluid(tank,'DOMAIN')
d.domain_type = 'LIQUID'
d.resolution_max = int(resolution)
d.simulation_method = 'FLIP'
d.flip_ratio = .94
d.timesteps_max, d.timesteps_min = 8, 3
d.cfl_condition = 2
d.use_mesh = True
d.mesh_scale, d.mesh_particle_radius = 2, 1.55
d.cache_type, d.cache_directory = 'ALL', str(cache)
d.cache_frame_start, d.cache_frame_end = 1, scene.frame_end
for side in ('front','back','right','left','top','bottom'):
    setattr(d,'use_collision_border_'+side,True)
bpy.context.view_layer.objects.active = tank
scene.frame_set(1)
bpy.ops.wm.save_as_mainfile(filepath=str(root/f'Rig-{resolution}.blend'),compress=True)
if 'FINISHED' not in bpy.ops.fluid.bake_all():
    raise RuntimeError('Bake failed')
with (root/f'flip-{resolution}.csv').open('w',newline='') as stream:
    writer = csv.writer(stream)
    writer.writerow(['frame','seconds','total_ml','below_80mm_ml','lowest_mm'])
    for n in range(scene.frame_end):
        scene.frame_set(n+1)
        evaluated = tank.evaluated_get(bpy.context.evaluated_depsgraph_get())
        mesh = evaluated.to_mesh()
        v = np.empty((len(mesh.vertices),3),np.float32)
        mesh.vertices.foreach_get('co',v.ravel())
        matrix = np.array(evaluated.matrix_world)
        v = v @ matrix[:3,:3].T + matrix[:3,3]
        mesh.calc_loop_triangles()
        f = np.empty((len(mesh.loop_triangles),3),np.int32)
        mesh.loop_triangles.foreach_get('vertices',f.ravel())
        evaluated.to_mesh_clear()
        if len(v)<200 or not np.isfinite(v).all():
            raise ValueError(f'Bad mesh at {n}')
        total, below = volumes(v,f,.08)
        writer.writerow((n,n/30,total,below,v[:,2].min()*1000))
        np.savez(cache/f'water-{n}.npz',v=v,f=f)
