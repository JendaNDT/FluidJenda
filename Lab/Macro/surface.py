"""Reconstruct closed liquid meshes from the original C++ laboratory runs."""
import csv
from itertools import product
from pathlib import Path
import sys
import numpy as np
from scipy import ndimage, sparse
from skimage.measure import marching_cubes


def volume(v, f):
    a, b, c = v[f].transpose(1, 0, 2)
    return np.einsum('ij,ij->', a, np.cross(b, c)) / 6


def extract(p, kind, angle):
    # Lengths in particle spacings. Trilinear splat onto a regular grid.
    h = .32 if kind == 'pour' else .23
    blur = .46 if kind == 'pour' else .88
    origin = np.floor(p.min(0) - 4) + .043
    q = (p-origin) / h
    grid = np.zeros(np.ceil(q.max(0)+4/h).astype(int), dtype='f')
    base = np.floor(q).astype(int)
    for offset in product((0, 1), repeat=3):
        indices = base + offset
        np.add.at(grid, tuple(indices.T), np.prod(1-np.abs(q-indices), axis=1))
    grid = ndimage.gaussian_filter(grid, blur/h, mode='constant') / h**3
    x, y, z = [a*h+b for a, b in zip(np.ogrid[tuple(slice(n) for n in grid.shape)], origin)]
    if kind == 'wet':
        # Complete the missing half-kernel at a plane before cutting the base.
        from scipy.special import ndtr
        grid /= np.maximum(.25, ndtr(z/blur))
    if kind == 'pour':
        # Same rectangular vessel and axis of rotation as Particles/Pour.h.
        c, s = np.cos(np.radians(angle)), np.sin(np.radians(angle))
        u = x*c-(z-23.5)*s + 5
        w = x*s+(z-23.5)*c
        outside = np.maximum(np.maximum(np.abs(u)-5.8, np.abs(y)-5.8), np.maximum(w, -13.8-w))
        inside = np.minimum(np.minimum(5-np.abs(u), 5-np.abs(y)), w+13)
        wall = np.minimum(np.maximum(inside, outside), np.minimum(7.5-np.abs(y), np.minimum(x+18, 24-x)))
        wall = np.minimum(wall, z)
    elif kind == 'wet':
        wall = z
    # Fit the isovalue to the ledger volume. Leave particle positions unchanged.
    target = len(p)
    low, high = 0., 1.
    level = .37
    for _ in range(13):
        field = grid-level
        if kind != 'free':
            field = np.minimum(field, wall*.9)
        v, f, _, _ = marching_cubes(field, 0., allow_degenerate=False)
        v = v.astype(float)*h + origin
        vol = volume(v, f)
        if vol < 0:
            f = f[:, ::-1]
            vol = -vol
        if abs(vol-target) < target*.001:
            break
        if vol < target:
            high = level
        else:
            low = level
        level = (low+high)*.5
    return v, f


def mesh(p, kind, angle, groups):
    # Never smooth across the air gap of the two disconnected seeds.
    if kind == 'free' and groups == 2:
        a, b = [extract(chunk, kind, angle) for chunk in (p[p[:, 0]<0], p[p[:, 0]>=0])]
        v, f = np.vstack((a[0], b[0])), np.vstack((a[1], b[1]+len(a[0])))
    else:
        v, f = extract(p, kind, angle)
    edges = np.vstack((f[:, :2], f[:, 1:], f[:, ::2]))
    i, j = np.sort(edges).T
    adj = sparse.coo_matrix((np.ones(len(i)), (i, j)), shape=(len(v),)*2).tocsr()
    if not np.all(adj.data == 2):
        raise ValueError('Open or non-manifold mesh')
    count, labels = sparse.csgraph.connected_components(adj, directed=False)
    if kind != 'pour' and count != groups:
        raise ValueError(f'Topology changed: {groups} -> {count}')
    if count == 2 and kind == 'free':
        spans = sorted((v[labels == k, 0].min(), v[labels == k, 0].max()) for k in range(2))
        if spans[0][1] >= spans[1][0]:
            raise ValueError('Surfaces overlap')
    vol = volume(v, f)
    if not np.isfinite(v).all() or abs(vol-len(p)) > .002*len(p):
        raise ValueError(f'Bad volume {vol} for {len(p)} particles')
    return v, f, vol, count


def records(root):
    with (root/'drops.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    data = np.fromfile(root/'drops.bin', 'u1').reshape(-1, 3, 3).astype('i')
    data = (data @ [1, 256, 65536]-250000)/10000
    off = 0
    for i, row in enumerate(rows):
        n = int(row['count'])
        p = data[off:off+n]
        off += n
        k = int(row['scene'])
        if int(row['on']):
            yield k, i%81, float(row['time_ms'])/1000, p, 0., int(row['components']), 0
    if len(rows) != 8*81 or off != len(data):
        raise ValueError('Incomplete drop data')
    with (root/'flow.csv').open() as stream:
        rows = list(csv.DictReader(stream))
    xyz = np.fromfile(root/'flow.xyz.bin', '<u2').reshape(len(rows), 400, 3)
    for row, points in zip(rows, xyz):
        if row['scene'] == 'pour' and int(row['viscosity']):
            t = float(row['time_s'])
            if sum(int(row[key]) for key in ('source_ml','transit_ml','received_ml')) != 400:
                raise ValueError('Bad ledger')
            yield 3+int(row['id']), round(t*30), t, (points.astype(float)-2000)/100, float(row['angle_deg']), 0, int(row['received_ml'])


def main(root):
    folder = root/'mesh'
    folder.mkdir(exist_ok=True)
    with (root/'surface.csv').open('w', newline='') as stream:
        report = csv.writer(stream)
        report.writerow('scene frame seconds angle_deg received_ml particles shells mesh_mm3 ledger_mm3 error_pct'.split())
        for k, frame, time, p, angle, groups, received in records(root):
            kind = 'wet' if k<3 else 'free' if k==3 else 'pour'
            mm = .125 if k<4 else 10.
            v, f, vol, count = mesh(p, kind, angle, groups)
            np.savez(folder/f'{k}-{frame}.npz', v=(v*mm).astype('f'), f=f.astype('i'))
            report.writerow([k, frame, time, angle, received, len(p), count, vol*mm**3,
                             len(p)*mm**3, 100*(vol/len(p)-1)])
            if frame%10 == 0:
                print(k, frame, count, vol, flush=True)


if __name__ == '__main__':
    main(Path(sys.argv[1]))
