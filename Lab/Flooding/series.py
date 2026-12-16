"""Reproduce the two extended v33 trajectories and verify their volume budgets."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys
from statistics import fmean

repo = Path(__file__).resolve().parents[2]
build = repo/'build/flooding'
runs = build/'series'
archive = repo/'docs/protokoly/zaplaveni'
radii = (48, 38)
tank = 89.1  # ml per mm
end = 1200
old_end = 486


def read(folder, key):
    with (folder/(key+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]


def near(a, b, where, tol=1e-6):
    if not abs(a-b) <= tol:
        raise ValueError(f'{where}: {a} differs from {b}')


def cut(width, depth, rim, angle, level):
    """Clip the rotated cross section at the waterline, then extrude (mm -> ml)."""
    c, s = math.cos(angle), math.sin(angle)
    half = width/2
    vertices = [(x*c+z*s, rim+z*c-x*s-level)
                for x, z in [(-half, 0), (half, 0), (half, -depth), (-half, -depth)]]
    clipped = []
    for (x, y), (a, b) in zip(vertices, vertices[1:]+vertices[:1]):
        if y <= 0:
            clipped.append((x, y))
        if (y <= 0) != (b <= 0):
            clipped.append((x-y*(a-x)/(b-y), 0))
    twice = sum(x*b-y*a for (x, y), (a, b) in zip(clipped, clipped[1:]+clipped[:1]))
    return abs(twice)*width/2000


def solve(row):
    angle = math.radians(row['angle_deg'])
    rim = row['base_mm']+90*math.cos(angle)
    outside = row['particles']-row['inside_ml']
    lo, hi = 0., 360.
    for _ in range(45):
        h = (lo+hi)/2
        if tank*h-cut(150, 90, rim, angle, h) < outside:
            lo = h
        else:
            hi = h
    envelope = cut(150, 90, rim, angle, h)
    shell = envelope-cut(120, 75, rim, angle, h)
    far = 2*row['far_mean_z_mm']
    return h, envelope, shell, cut(150, 90, rim, angle, far)


def compare_cpp(exe, rows, expected):
    lines = [f"{r['base_mm']} {math.radians(r['angle_deg'])} "
             f"{r['particles']-r['inside_ml']} {2*r['far_mean_z_mm']}" for r in rows]
    result = subprocess.run([exe], input='\n'.join(lines)+'\n', text=True,
                            capture_output=True, check=True).stdout.splitlines()
    assert len(result) == len(expected)
    for i, (line, reference) in enumerate(zip(result, expected)):
        values = list(map(float, line.split()))
        assert len(values) == 4
        for a, b in zip(values, reference):
            near(a, b, ('C++ vs polygon', i))


def save(folder, key, rows):
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=rows[0].keys(), lineterminator='\n')
    writer.writeheader()
    for r in rows:
        writer.writerow({k: f'{v:.6f}' if isinstance(v, float) else v for k, v in r.items()})
    file = folder/(key+'.csv')
    if folder == archive:
        assert file.read_text(encoding='ascii') == buf.getvalue(), key
    else:
        file.write_text(buf.getvalue(), encoding='ascii')


def inspect(rows, radius, reference=None, old=None):
    assert len(rows) == end+1
    if old is not None:
        assert len(old) == old_end+1
        for i, (a, b) in enumerate(zip(rows, old)):
            for field in b:
                near(a[field], b[field], ('v33', radius, i, field))
    geometry = [solve(r) for r in rows]
    if reference:
        compare_cpp(reference, rows, geometry)
    previous = incoming = outgoing = 0
    derived = []
    for i, (r, (h, envelope, shell, at_far)) in enumerate(zip(rows, geometry)):
        at = (radius, i)
        assert all(map(math.isfinite, r.values())), at
        near(r['time_s'], i/60, at)
        near(r['delivered_ml']+r['pending_ml'], min(756, max(0, i-30)*3), at)
        near(r['particles'], 9342+r['delivered_ml'], at)
        near(r['inside_ml'], r['from_bath_ml']+r['from_feed_ml'], at)
        near(r['reserve_g'], 425-r['inside_ml'], at)
        for k in ('particles', 'from_bath_ml', 'from_feed_ml', 'entered_ml', 'left_ml', 'central_ml', 'far_ml'):
            assert r[k] >= 0 and r[k].is_integer(), (at, k)
        assert 0 < r['far_ml'] <= r['particles']-r['inside_ml']-r['central_ml'], at
        assert r['from_feed_ml'] <= r['delivered_ml']+1e-7 and r['from_bath_ml'] <= 9342, at
        incoming += r['entered_ml']
        outgoing += r['left_ml']
        near(r['inside_ml'], r['delivered_ml']+incoming-outgoing, at)
        theta = math.radians(r['angle_deg'])
        rim = r['base_mm']+90*math.cos(theta)
        tilt = 75*abs(math.sin(theta))
        assert r['base_mm']-tilt >= 10-1e-6 and abs(theta) < .25, at
        near(r['low_mm'], rim-tilt, at)
        near(r['high_mm'], rim+tilt, at)
        if i:
            near(.096*(r['velocity_mm_s']-previous),
                 r['water_N']+r['stop_N']-1.6*9.81, at)
        previous = r['velocity_mm_s']
        outside = r['particles']-r['inside_ml']
        near(tank*h-envelope, outside, at)
        assert 0 <= shell <= 945.000001 and shell <= envelope <= 2025.000001, at
        far = 2*r['far_mean_z_mm']
        # A separate, noisy estimate based on particle positions, never fed back.
        derived.append(dict(time_s=r['time_s'], outside_ml=outside, net_in_ml=incoming-outgoing,
                            level_mm=h, envelope_ml=envelope, shell_ml=shell,
                            far_mm=far, far_count_mm=r['far_ml']/45,
                            far_error_mm=far-h, far_volume_error_ml=tank*far-outside-at_far,
                            central_error_ml=r['central_ml']-10*r['base_mm'],
                            upper_limit_N=(2025-1600-r['inside_ml'])*.00981,
                            static_net_N=(envelope-1600-r['inside_ml'])*.00981))
    near(rows[-1]['delivered_ml'], 756, radius)
    return derived


def audit(folder, reference=None):
    data, summary = {}, []
    for radius in radii:
        rows = read(folder, f'fill-{radius}')
        old = read(archive.parent/'vrstvy', f'fill-10-{radius}') if folder == archive else None
        values = inspect(rows, radius, reference, old)
        save(folder, f'balance-{radius}', values)
        data[radius] = [r | v for r, v in zip(rows, values)]
        for t in (old_end, 600, 720, 900, 1080, end):
            current = data[radius][t]
            window = data[radius][t-59:t+1]
            summary.append(dict(radius_mm=radius/10, time_s=current['time_s'],
                                base_mm=current['base_mm'], rim_mm=current['high_mm'],
                                bath_ml=current['from_bath_ml'], feed_ml=current['from_feed_ml'],
                                inside_ml=current['inside_ml'], outside_ml=current['outside_ml'],
                                envelope_ml=current['envelope_ml'], shell_ml=current['shell_ml'],
                                level_mm=current['level_mm'], far_mm=current['far_mm'],
                                dh_mm=current['base_mm']-data[radius][t-60]['base_mm'],
                                entry_ml=sum(r['entered_ml'] for r in window),
                                exit_ml=sum(r['left_ml'] for r in window),
                                stop_N=max(r['stop_N'] for r in window),
                                mean_water_N=fmean(r['water_N'] for r in window),
                                mean_static_water_N=fmean(r['static_net_N']+1.6*9.81 for r in window),
                                mean_force_error_N=fmean(r['water_N']-1.6*9.81-r['static_net_N'] for r in window),
                                mean_no_inflow_upper_N=fmean((2025-1600-r['delivered_ml'])*.00981 for r in window),
                                mean_far_error_mm=fmean(r['far_error_mm'] for r in window),
                                mean_central_error_ml=fmean(r['central_error_ml'] for r in window)))
    save(folder, 'summary', summary)
    print('2 runs, 2402 frames, conservation and displacement validated')
    return data


def generate():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release', '--parallel', '2',
                    '--target', 'FillRuns', 'FloodReference'], check=True)

    def exe(name):
        name += '.exe' if sys.platform == 'win32' else ''
        return next(p/name for p in (obj/'Release', obj) if (p/name).is_file())

    for r in radii:
        subprocess.run([exe('FillRuns'), runs/f'fill-{r}.csv', '10', '756', '180', '480',
                        'half', str(r), '858', 'balance'], check=True)
    return exe('FloodReference')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument('--check', action='store_true')
    modes.add_argument('--audit', action='store_true')
    parser.add_argument('--reference')
    args = parser.parse_args()
    exe = args.reference if args.audit or args.check else generate()
    audit(archive if args.audit else runs, exe)
