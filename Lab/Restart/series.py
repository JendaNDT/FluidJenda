"""Split four v36 checkpoints into paired trials. All forces are signed upwards."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import gzip
import io
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Hold import series as hold

build = repo/'build/restart'
runs = build/'series'
archive = repo/'docs/protokoly/restart'
cases = hold.cases
near = hold.gap.near
branches = ('keep', 'zero')
forces = ('water_N', 'density_N', 'bottom_N', 'bottom_density_N')
counts = ('below_ml', 'lower_ml', 'upper_ml', 'on_block_ml', 'on_floor_ml')
speeds = ('rms_mm_s', 'layer_mm_s', 'vertical_mm_s', 'outward_mm_s')
hz = 480


def checkpoint(folder, direction, radius, compare_paths=True):
    label = f'{direction}-{radius}'
    if folder == archive:
        with gzip.open(folder/f'{label}.state.gz', 'rt', encoding='ascii') as f:
            lines = f.read().splitlines()
    else:
        lines = (folder/f'path-{label}.csv.state').read_text(encoding='ascii').splitlines()
    assert len(lines) == 10451
    r, stage, height, time = map(float, lines[0].split())
    assert r == radius and stage == hold.stages[direction]
    near(height, .0175, 1e-12)
    last = hold.arrival(direction)+hold.release
    near(time, last/60, 1e-9)
    with (hold.archive/f'{label}.csv').open(encoding='ascii') as f:
        baseline = list(csv.DictReader(f))[:last+1]
    assert len(baseline) == last+1
    if folder != archive and compare_paths:
        with (folder/f'path-{label}.csv').open(encoding='ascii') as f:
            path = list(csv.DictReader(f))
        assert len(path) == len(baseline)
        for old, new in zip(baseline, path):
            for field, value in old.items():
                near(float(value), float(new[field]))
    # Reconstruct the layer from the stored coordinates, independently of C++.
    sq = layer = 0.
    totals = dict.fromkeys(counts, 0)
    for line in lines[1:-1]:
        x, y, z, vx, vy, vz = map(float, line.split())
        v2 = vx*vx+vy*vy+vz*vz
        sq += v2
        if max(abs(x-.165), abs(y-.135)) < .075 and z < height:
            layer += v2
            totals['below_ml'] += 1
            totals['lower_ml' if z < height/2 else 'upper_ml'] += 1
            totals['on_block_ml'] += height-z <= radius*.0001+1e-9
            totals['on_floor_ml'] += z <= .0048+1e-9
    totals['rms_mm_s'] = 1000*math.sqrt(sq/10449)
    totals['layer_mm_s'] = 1000*math.sqrt(layer/totals['below_ml'])
    for k, value in totals.items():
        near(value, float(baseline[-1][k]))
    ref = [float(v)*hz for v in lines[-1].split()]
    assert len(ref) == len(forces)
    return {k:float(v) for k,v in baseline[-1].items()}, dict(zip(forces, ref))


def read(path, start, reference, steps=hz, *, labels=branches):
    result = {k: [] for k in labels}
    with path.open(encoding='ascii') as f:
        for i, row in enumerate(csv.DictReader(f)):
            branch = row.pop('branch')
            assert branch == labels[i%2]
            v = {k: float(x) for k,x in row.items()}
            assert all(math.isfinite(x) for x in v.values())
            tick = i//2
            near(v['tick'], tick)
            near(v['time_s'], tick/hz, 1e-12)
            near(v['total_ml'], 10449)
            for k in counts:
                assert v[k].is_integer() and 0 <= v[k] <= v['below_ml']
            assert 0 < v['below_ml'] < 10449 and v['lower_ml']+v['upper_ml'] == v['below_ml']
            assert v['on_block_ml'] <= v['upper_ml'] and v['on_floor_ml'] <= v['lower_ml']
            assert 0 <= v['vertical_mm_s'] <= v['layer_mm_s']+1e-9
            assert abs(v['outward_mm_s']) <= v['layer_mm_s']+1e-9 and v['rms_mm_s'] >= 0
            if tick == 0:
                for k in counts:
                    near(v[k], start[k])
                for k in speeds:
                    near(v[k], start[k] if branch == 'keep' else 0)
                for k in forces:
                    near(v[k], 0)
            if tick == 1 and branch == 'keep':
                for k in forces:
                    near(v[k], reference[k], 1e-7)
            v['top_N'] = v['bottom_N']-v['water_N']
            v['top_density_N'] = v['bottom_density_N']-v['density_N']
            v['contact_N'] = v['water_N']-v['density_N']
            for side in ('bottom','top'):
                assert -1e-8 <= v[side+'_density_N'] <= v[side+'_N']+1e-8
            result[branch].append(v)
    assert all(len(s) == steps+1 for s in result.values())
    return result


def summary(data):
    fields = ('water_N','contact_N','density_N','bottom_N','top_N','layer_mm_s','rms_mm_s',
              'below_ml','on_block_ml','on_floor_ml')
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    w.writerow(['direction','radius_mm','branch','first_tick','last_tick',*fields,'effect_N'])
    for (d, radius), pair in data.items():
        for lo, hi in ((1,1),(1,8),(1,96),(385,480),(1,480)):
            force = {}
            for b in branches:
                interval = pair[b][lo:hi+1]
                means = [fmean(v[k] for v in interval) for k in fields]
                force[b] = means[0]
                w.writerow([d, radius/10, b, lo, hi, *(f'{x:.8f}' for x in means),
                            f"{force[b]-force['keep']:.8f}"])
    return buf.getvalue()


def audit(folder, compare_paths=True):
    data = {}
    for d, r in cases:
        start, reference = checkpoint(folder,d,r,compare_paths)
        data[d,r] = read(folder/f'{d}-{r}.csv', start, reference)
    path = folder/'summary.csv'
    if folder == archive:
        assert path.read_text(encoding='ascii') == summary(data)
    else:
        path.write_text(summary(data), encoding='ascii')
    print('4 checkpoints, 8 branches, 3840 impulses checked')
    return data


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        path, out = Path(tmp)/'trial.state', Path(tmp)/'trial.csv'
        for d, r in cases:
            label = f'{d}-{r}'
            start, reference = checkpoint(archive,d,r)
            path.write_bytes(gzip.decompress((archive/f'{label}.state.gz').read_bytes()))
            subprocess.run([exe, path, out, '4'], check=True)
            samples = read(out, start, reference, 4)
            expected = read(archive/f'{label}.csv', start, reference)
            for b in branches:
                for i, row in enumerate(samples[b]):
                    for k,v in row.items():
                        near(v, expected[b][i][k])
        # Bad reference impulses must never pass the continuity test.
        lines = path.read_text(encoding='ascii').splitlines()
        lines[-1] = '0 0 0 0'
        path.write_text('\n'.join(lines), encoding='ascii')
        assert subprocess.run([exe, path, out, '1']).returncode == 6
        path.write_text(lines[0], encoding='ascii')
        assert subprocess.run([exe, path, out, '1']).returncode == 3


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    group.add_argument('--replay', action='store_true', help='use archived checkpoints instead of rebuilding approaches')
    args = parser.parse_args()
    if args.fresh:
        fresh(args.fresh.resolve())
        return
    if args.check or args.audit:
        audit(archive if args.audit else runs, compare_paths=False)
        return
    runs.mkdir(parents=True, exist_ok=True)
    gap_exe = hold.gap.compile_probe()
    subprocess.run(['cmake', '--build', gap_exe.parents[1] if gap_exe.parent.name == 'Release' else gap_exe.parent,
                    '--config', 'Release', '--target', 'RestartProbe'], check=True)
    exe = gap_exe.with_name('RestartProbe'+gap_exe.suffix)

    def simulate(case):
        d, r = case
        label = f'{d}-{r}'
        trace = runs/f'path-{label}.csv'
        state = runs/f'path-{label}.csv.state'
        if args.replay:
            state.write_bytes(gzip.decompress((archive/f'{label}.state.gz').read_bytes()))
        else:
            subprocess.run([gap_exe, trace, str(r), d, 'snapshot'], check=True)
        subprocess.run([exe, state, runs/f'{label}.csv'], check=True)

    with ThreadPoolExecutor(2) as pool:
        list(pool.map(simulate, cases))
    audit(runs, compare_paths=not args.replay)


if __name__ == '__main__':
    main()
