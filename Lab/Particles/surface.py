"""Reconstruct a closed, three-dimensional isosurface from each particle cloud."""
from pathlib import Path
import csv
import sys
import numpy as np
from scipy.ndimage import gaussian_filter
from skimage.measure import marching_cubes


def reconstruct(p,d):
    dx = d*2/3
    origin = np.floor(p.min(0)/dx-6)*dx
    coords = (p-origin)/dx
    size = np.ceil(coords.max(0)+7).astype(int)
    density = np.zeros(size,dtype=np.float32)
    cells = np.floor(coords).astype(int)
    fraction = coords-cells
    # Trilinear deposition preserves total sample volume before smoothing.
    for offset in np.ndindex(2,2,2):
        weights = np.where(offset,fraction,1-fraction).prod(axis=1)
        np.add.at(density,tuple((cells+offset).T),weights*(d/dx)**3)
    density = gaussian_filter(density,.7*d/dx,mode='constant')
    if not np.isclose(density.sum(dtype=np.float64)*dx**3,len(p)*d**3,rtol=1.e-5):
        raise ValueError('volume lost at density grid boundary')
    vertices,faces,_,_ = marching_cubes(density,level=.5,allow_degenerate=False)
    vertices = (origin+vertices*dx).astype(np.float32)
    # Choose the outward orientation via signed enclosed volume.
    a,b,c = vertices[faces].astype(np.float64).transpose(1,0,2)
    vol = np.einsum('ij,ij->',a,np.cross(b,c))/6.
    if vol<0:
        faces = faces[:,::-1]
    return vertices, np.ascontiguousarray(faces,dtype=np.int32),abs(vol)


def level(xyz,tri,x,y):
    # Vertical ray, nearest surface triangle from above (same test as v21).
    v = xyz[tri].astype(np.float64)
    hit = (v[:,:,0].min(1)<=x)&(v[:,:,0].max(1)>=x)&(v[:,:,1].min(1)<=y)&(v[:,:,1].max(1)>=y)
    a,b,c = v[hit].transpose(1,0,2)
    u,v = b-a,c-a
    det = u[:,0]*v[:,1]-u[:,1]*v[:,0]
    with np.errstate(divide='ignore',invalid='ignore'):
        s = ((x-a[:,0])*v[:,1]-(y-a[:,1])*v[:,0])/det
        t = ((y-a[:,1])*u[:,0]-(x-a[:,0])*u[:,1])/det
        inside = (np.abs(det)>1.e-12)&(s>=-1.e-9)&(t>=-1.e-9)&(s+t<=1.+1.e-9)
    if not inside.any():
        raise ValueError(f'No surface at {x},{y}')
    return (a[inside,2]+s[inside]*u[inside,2]+t[inside]*v[inside,2]).max()


def run(root):
    with (root/'particles.csv').open() as f:
        rows = list(csv.DictReader(f))
    count,d = int(rows[0]['count']),float(rows[0]['spacing_m'])
    if len(rows)!=49 or any(int(r['count'])!=count or int(r['frame'])!=k+1 or
                            abs(float(r['time_s'])-k/24)>1.e-9 for k,r in enumerate(rows)):
        raise ValueError('Incomplete run')
    frames = np.fromfile(root/'xyz.f32',dtype='<f4').reshape(len(rows),count,3)
    if not np.isfinite(frames).all():
        raise ValueError('Invalid coordinates')
    probes = [(-.5,0),(0,-.4),(.675,0),(.59,.43)]
    with (root/'levels.csv').open('w',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(['frame','inlet_z_m','side_z_m','exit_z_m','staff_z_m','mesh_m3'])
        for k,cloud in enumerate(frames,1):
            xyz,tri,vol = reconstruct(cloud,d)
            heights = [level(xyz,tri,*xy) for xy in probes]
            np.savez_compressed(root/f'liquid-{k:02}.npz',xyz=xyz,tri=tri)
            writer.writerow([k]+[round(value,7) for value in heights+[vol]])
            if k in (1,18,30,49):
                print(k,len(xyz),round(vol,5),[round(float(a),4) for a in heights],flush=True)

if __name__=='__main__':
    run(Path(sys.argv[1]))
