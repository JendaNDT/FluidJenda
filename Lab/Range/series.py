"""Compare two separation distances with identical positions and zero velocities."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import gzip
import io
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Restart import series as restart

build = repo/'build/range'
runs = build/'series'
archive = repo/'docs/protokoly/dosah'
cases, near, hz = restart.cases, restart.near, restart.hz
branches = ('9','8')
reference = restart.hold.gap.buoyancy
weight = restart.hold.gap.weight


def inspect(path, direction, radius, steps=hz):
    label = f'{direction}-{radius}'
    start, ref = restart.checkpoint(restart.archive,direction,radius)
    old = restart.read(restart.archive/f'{label}.csv', start, ref)['zero']
    pair = restart.read(path, start, ref, steps, labels=branches)
    for i, row in enumerate(pair['9']):
        for k, value in old[i].items():
            near(row[k], value)
    assert pair['9'][0] == pair['8'][0]
    for rows in pair.values():
        for r in rows:
            assert 0 < r['min_mm'] <= r['gap_min_mm'] <= 10
            for key in ('pairs_1','pairs_6','pairs_8','gap_pairs_8'):
                assert r[key].is_integer()
            assert 0 <= r['pairs_1'] <= r['pairs_6'] <= r['pairs_8']
            assert 0 <= r['gap_pairs_8'] <= min(r['pairs_8'],r['below_ml']*(r['below_ml']-1)/2)
            for k in (1,6,8):
                if abs(r['min_mm']-k)>1e-8:
                    assert (r['min_mm']<k) == (r[f'pairs_{k}']>0)
            if abs(r['gap_min_mm']-8)>1e-8:
                assert (r['gap_min_mm']<8) == (r['gap_pairs_8']>0)
            r['error_N'] = r['water_N']-reference
            r['net_N'] = r['water_N']-weight
            r['bottom_contact_N'] = r['bottom_N']-r['bottom_density_N']
    return pair


def summary(data):
    fields = ('water_N error_N net_N bottom_N top_N bottom_contact_N contact_N density_N '
              'rms_mm_s layer_mm_s below_ml pairs_8 gap_pairs_8').split()
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    w.writerow(['direction','radius_mm','range_mm','first_tick','last_tick',*fields,
                'min_mm','gap_min_mm','peak_pairs_6','peak_pairs_1'])
    for (d, radius), pair in data.items():
        for lo,hi in ((1,1),(1,96),(385,480),(1,480)):
            for b in branches:
                interval = pair[b][lo:hi+1]
                means = [fmean(v[k] for v in interval) for k in fields]
                minima = [min(v[k] for v in interval) for k in ('min_mm','gap_min_mm')]
                peaks = [int(max(v[k] for v in interval)) for k in ('pairs_6','pairs_1')]
                w.writerow([d, radius/10, b, lo, hi, *(f'{x:.8f}' for x in means+minima), *peaks])
    return buf.getvalue()


def audit(folder):
    data = {(d,r):inspect(folder/f'{d}-{r}.csv', d,r) for d,r in cases}
    path = folder/'summary.csv'
    if folder == archive:
        assert path.read_text(encoding='ascii') == summary(data)
    else:
        path.write_text(summary(data), encoding='ascii')
    print('8 trials, 3840 steps, 1920 control steps compared with v37')
    return data


def run(exe, folder, d, r, steps):
    label = f'{d}-{r}'
    with tempfile.TemporaryDirectory() as tmp:
        state = Path(tmp)/'trial.state'
        state.write_bytes(gzip.decompress((restart.archive/f'{label}.state.gz').read_bytes()))
        subprocess.run([exe, state, folder/f'{label}.csv','range',str(steps)], check=True)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        for d,r in cases:
            run(exe,Path(tmp),d,r,4)
            rows = inspect(Path(tmp)/f'{d}-{r}.csv',d,r,4)
            expected = inspect(archive/f'{d}-{r}.csv',d,r)
            for b in branches:
                for i,row in enumerate(rows[b]):
                    for k,v in row.items():
                        near(v,expected[b][i][k])


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    args = parser.parse_args()
    if args.fresh:
        fresh(args.fresh.resolve())
        return
    if not (args.check or args.audit):
        runs.mkdir(parents=True, exist_ok=True)
        core = build.parent/'core'
        subprocess.run(['cmake','-S',repo,'-B',core,'-DCMAKE_BUILD_TYPE=Release'],check=True)
        subprocess.run(['cmake','--build',core,'--config','Release','--target','RestartProbe'],check=True)
        exe = next(p/name for p in (core,core/'Release') for name in ('RestartProbe','RestartProbe.exe')
                   if (p/name).is_file())
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda case:run(exe,runs,*case,hz), cases))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
