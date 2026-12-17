"""Reproduce the v35 paths, wait for five seconds and release at the same gap."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Gap import series as gap

build = repo/'build/hold'
runs = build/'series'
archive = repo/'docs/protokoly/vydrz'
stages = {'down': 4, 'up': 10}
release, end = 300, 420  # 60 Hz samples relative to the end of the approach
cases = [(direction, radius) for direction in stages for radius in gap.radii]


def arrival(direction):
    return stages[direction]*gap.pitch+9


def check_layer(r, radius):
    for k in ('lower_ml', 'upper_ml', 'on_block_ml', 'on_floor_ml', 'below_ml'):
        assert 0 <= r[k] <= r['below_ml'] and r[k].is_integer(), (r['frame'], k)
    assert r['lower_ml']+r['upper_ml'] == r['below_ml']
    assert r['on_block_ml']+r['on_floor_ml'] <= r['below_ml']
    assert 0 <= r['vertical_mm_s'] <= r['layer_mm_s']+1e-8
    assert abs(r['outward_mm_s']) <= r['layer_mm_s']+1e-8
    assert r['layer_mm_s']**2*r['below_ml'] <= r['rms_mm_s']**2*r['total_ml']+1e-6
    if r['gap_mm'] > 2*max(4.8, radius/10)+1e-6:
        assert r['on_floor_ml'] <= r['lower_ml'] and r['on_block_ml'] <= r['upper_ml']


def inspect(path, direction, radius, frames=None, compare=False, *, layers=0, mass_kg=gap.mass):
    first = arrival(direction)
    if frames is None:
        frames = first+end
    rows = gap.read(path, frames, stop_stage=stages[direction], release_frame=first+release,
                    layers=layers, mass_kg=mass_kg)
    for i, r in enumerate(rows):
        if first <= i <= first+release:
            gap.near(r['gap_mm'], 17.5+10*layers)
            gap.near(r['velocity_mm_s'], 0)
        check_layer(r, radius)
    # A centre exactly on the midplane belongs to the upper half.
    assert rows[0]['lower_ml'] == 225*((2+layers)//2)
    assert rows[0]['upper_ml'] == 225*((3+layers)//2)
    if compare:
        # The last 27 stationary frames of v35 are the first 0.45 s of this hold.
        old = gap.archive/f'gap-{radius}.csv'
        with old.open(encoding='ascii') as f:
            original = list(csv.DictReader(f))
        count = first+28
        assert len(original) >= count and len(rows) >= count
        for i in range(count):
            for field, value in original[i].items():
                gap.near(rows[i][field], float(value))
    return rows


def summary(data):
    fields = ('water_N error_N bottom_N top_N bottom_error_N top_error_N contact_N density_N '
              'rms_mm_s layer_mm_s vertical_mm_s outward_mm_s below_ml central_ml '
              'lower_ml upper_ml on_block_ml on_floor_ml far_mm').split()
    out = io.StringIO()
    writer = csv.writer(out, lineterminator='\n')
    writer.writerow(['direction', 'radius_mm', 'time_s', 'window_s', 'gap_mm', 'change_mm',
                     'velocity_mm_s', *fields])
    for (direction, radius), rows in data.items():
        aligned = rows[arrival(direction):]
        for i in (27, 60, 120, 180, 240, release, 360, end):
            n = 12 if i <= release else 60
            means = [fmean(r[k] for r in aligned[i-n+1:i+1]) for k in fields]
            values = [i/60, n/60, aligned[i]['gap_mm'], aligned[i]['gap_mm']-aligned[i-n]['gap_mm'],
                      aligned[i]['velocity_mm_s'], *means]
            writer.writerow([direction, radius/10, *(f'{x:.6f}' for x in values)])
    return out.getvalue()


def audit(folder):
    data = {}
    for direction, radius in cases:
        path = folder/f'{direction}-{radius}.csv'
        data[direction, radius] = inspect(path, direction, radius, compare=True)
    path = folder/'summary.csv'
    if folder == archive:
        assert path.read_text(encoding='ascii') == summary(data)
    else:
        path.write_text(summary(data), encoding='ascii')
    print(f'{len(data)} paths, {sum(map(len, data.values()))} samples, v35 overlaps verified')
    return data


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    args = parser.parse_args()
    if args.fresh:
        with tempfile.TemporaryDirectory() as tmp:
            for direction, radius in cases:
                path = Path(tmp)/'short.csv'
                subprocess.run([args.fresh.resolve(), path, str(radius), direction, '4'], check=True)
                rows = inspect(path, direction, radius, frames=4)
                assert rows[-1]['layer_mm_s'] > 0
                assert not path.with_suffix('.csv.bin').stat().st_size
                invalid = arrival(direction)+end+1
                run = subprocess.run([args.fresh.resolve(), path, str(radius), direction, str(invalid)])
                assert run.returncode == 2
        return
    if not (args.check or args.audit):
        runs.mkdir(parents=True, exist_ok=True)
        exe = gap.compile_probe()

        def run(case):
            direction, radius = case
            subprocess.run([exe, runs/f'{direction}-{radius}.csv', str(radius), direction], check=True)

        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run, cases))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
