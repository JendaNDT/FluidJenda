"""Common inputs for the two Blender passes. Coordinates and heights are metres."""
from pathlib import Path
import sys
import bpy
import numpy as np

args = sys.argv[sys.argv.index('--') + 1:]
root = Path(args[0]).resolve()
with (root/'brook.txt').open() as f:
    spec = f.readline().split()
    nx, ny, fps, frames = map(int, spec[:4])
    step_x, high, low = map(float, spec[4:])
    samples = np.fromstring(f.read(), sep=' ').reshape(frames+1, ny, nx)
assert nx == 2*ny and np.isfinite(samples).all() and samples[1:].min() >= 0
bed = samples[0]
depths = samples[1:]
x, y = np.meshgrid((np.arange(nx)+.5)*4/nx-2, (np.arange(ny)+.5)*2/ny-1)
scene = bpy.context.scene
scene.frame_start, scene.frame_end = 1, frames
scene.render.fps = fps
scene.unit_settings.system = 'METRIC'
scene.render.use_persistent_data = False
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)


def obj(name, verts, faces, collection=None):
    data = bpy.data.meshes.new(name)
    data.from_pydata(verts, [], faces)
    data.update()
    result = bpy.data.objects.new(name, data)
    (collection or scene.collection).objects.link(result)
    return result


def surface(name, height, bottom, collection=None):
    """Grid surface, perimeter skirt and floor. Keep the samples first for shape keys."""
    pts = np.stack((x,y,height),axis=2).reshape(-1,3).tolist()
    quads = [(i,i+1,i+1+nx,i+nx) for i in range(nx*(ny-1)) if i%nx<nx-1]
    loop = [*range(nx), *range(2*nx-1, nx*ny, nx),
            *range(nx*ny-2,nx*(ny-1)-1,-1), *range(nx*(ny-2),0,-nx)]
    base = len(pts)
    pts.extend((pts[i][0],pts[i][1],bottom) for i in loop)
    for k,i in enumerate(loop):
        j = (k+1)%len(loop)
        quads.append((i,base+k,base+j,loop[j]))
    quads.append(tuple(reversed(range(base,len(pts)))))
    return obj(name, pts, quads, collection)
