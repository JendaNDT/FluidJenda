"""Reproduce the 10 mm submerged block scan, audit the two impulse budgets."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
import math
from pathlib import Path
from statistics import fmean
import subprocess
import tempfile

repo = Path(__file__).resolve().parents[2]
build = repo/'build/gap'
runs = build/'series'
archive = repo/'docs/protokoly/mezera'
radii = (48, 38)
area = .15**2
mass = 2.356
weight = mass*9.81
buoyancy = .09*area*9810
pitch, release, end = 36, 504, 624


def near(value, expected, tolerance=1e-6):
    if not abs(value-expected) <= tolerance:
        raise ValueError(f'{value} expected {expected}')


def target(stage):
    return 20 if not stage else 10+2.5*abs(stage-7)


def check_frame(r, layers):
    z = r['gap_mm']
    waterline = 140+10*layers
    near(r['total_ml'], 10449+33*27*layers)
    assert 9.6 <= z < 50+10*layers and 0 < r['central_ml'] <= r['below_ml']
    assert r['above_ml'] > 0 and r['far_ml'] > 0
    assert r['far_ml']+r['below_ml']+r['above_ml'] <= r['total_ml']
    assert r['rms_mm_s'] >= 0 and r['retries'] >= 0
    near(r['bottom_N']-r['top_N'], r['water_N'])
    for side in ('bottom', 'top'):
        total, density = r[side+'_N'], r[side+'_density_N']
        assert 0 <= density <= total+1e-7
        r[side+'_contact_N'] = total-density
        r[side+'_Pa'] = total/area
    r['density_N'] = r['bottom_density_N']-r['top_density_N']
    r['contact_N'] = r['bottom_contact_N']-r['top_contact_N']
    near(r['density_N']+r['contact_N'], r['water_N'])
    r['error_N'] = r['water_N']-buoyancy
    # Both faces move with the nominal waterline when adding full layers.
    r['bottom_error_N'] = r['bottom_N']-9.81*(waterline-z)*area
    r['top_error_N'] = r['top_N']-9.81*(waterline-90-z)*area
    near(r['bottom_error_N']-r['top_error_N'], r['error_N'])
    r['central_error_ml'] = r['central_ml']-10*z
    r['far_mm'] = r['far_ml']/45


def read(path, frames, *, stop_stage=None, release_frame=release, layers=0, mass_kg=mass):
    """Check both the original sweep and an optional extended stop."""
    with path.open(encoding='ascii') as f:
        rows = [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]
    assert len(rows) == frames+1
    lift = 10*layers  # mm, measured from the new floor
    v = 0.
    for i, r in enumerate(rows):
        assert all(math.isfinite(x) for x in r.values()), i
        stage = max(0, (i-1)//pitch)
        if stop_stage is not None:
            stage = min(stage, stop_stage)
        near(r['frame'], i)
        near(r['stage'], stage)
        z = r['gap_mm']
        if i <= release_frame:
            t = min(1., (i-stage*pitch)/9)
            near(z-lift, target(stage)+(target(max(0, stage-1))-target(stage))*(1-t*t*(3-2*t)))
        else:
            # Dynamics from the independently integrated net water impulse.
            v += (r['water_N']-mass_kg*9.81)*1000/(mass_kg*60)
        near(r['velocity_mm_s'], v)
        check_frame(r, layers)
    first = rows[0]
    for k, x in dict(below_ml=450+225*layers, above_ml=675, central_ml=200+100*layers,
                     far_mm=140+lift, water_N=0).items():
        near(first[k], x)
    return rows


def summary(data):
    fields = ('bottom_N top_N water_N error_N bottom_error_N top_error_N bottom_Pa top_Pa '
              'bottom_density_N top_density_N bottom_contact_N top_contact_N density_N contact_N '
              'central_ml central_error_ml far_mm rms_mm_s').split()
    out = io.StringIO()
    writer = csv.writer(out, lineterminator='\n')
    writer.writerow(['radius_mm', 'phase', 'time_s', 'gap_mm', 'change_mm', 'velocity_mm_s', *fields])
    for radius, rows in data.items():
        for i in [*range(pitch, release+1, pitch), release+60, end]:
            stage = i//pitch-1
            phase = ('free' if i > release else 'start' if not stage else
                     'down' if 2 <= stage <= 7 else 'up')
            n = 60 if i > release else 12
            means = [fmean(r[k] for r in rows[i-n+1:i+1]) for k in fields]
            values = [i/60, rows[i]['gap_mm'], rows[i]['gap_mm']-rows[i-n]['gap_mm'],
                      rows[i]['velocity_mm_s'], *means]
            writer.writerow([radius/10, phase, *(f'{x:.6f}' for x in values)])
    return out.getvalue()


def audit(folder):
    data = {r: read(folder/f'gap-{r}.csv', end) for r in radii}
    path = folder/'summary.csv'
    if folder == archive:
        assert path.read_text(encoding='ascii') == summary(data)
    else:
        path.write_text(summary(data), encoding='ascii')
    print('2 scans, 28 holds and 2 releases, 1250 samples checked')
    return data


def compile_probe():
    core = build.parent/'core'
    subprocess.run(['cmake', '-S', repo, '-B', core, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', core, '--target', 'GapProbe', '--config', 'Release'], check=True)
    exe = next(p/name for p in (core, core/'Release') for name in ('GapProbe', 'GapProbe.exe')
               if (p/name).is_file())
    return exe


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    args = parser.parse_args()
    if args.fresh:
        with tempfile.TemporaryDirectory() as tmp:
            for r in radii:
                path = Path(tmp)/'short.csv'
                subprocess.run([args.fresh.resolve(), path, str(r), '6'], check=True)
                rows = read(path, 6)
                assert rows[-1]['bottom_N'] > rows[-1]['top_N'] > 0
                assert rows[-1]['bottom_density_N'] > 0
        return
    if not (args.check or args.audit):
        runs.mkdir(parents=True, exist_ok=True)
        exe = compile_probe()
        def run(r):
            subprocess.run([exe, runs/f'gap-{r}.csv', str(r)], check=True)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run, radii))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
