"""Use the chosen separation throughout the approach, hold and free motion."""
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
from Lab.Hold import series as hold

gap, arrival, release, end = hold.gap, hold.arrival, hold.release, hold.end
build = repo/'build/initial'
runs = build/'series'
archive = repo/'docs/protokoly/od-pocatku'
cases = [(d, r, s) for s in (8, 9) for r in gap.radii for d in ('up', 'down')]
peaks = ('peak_pairs_8', 'peak_gap_pairs_8', 'peak_pairs_6', 'peak_pairs_1')
minima = ('min_mm', 'gap_min_mm')


def filename(d, r, s):
    return f'{d}-{r}-{s}.csv'


def inspect(folder, d, r, s, frames=None):
    rows = hold.inspect(folder/filename(d, r, s), d, r, frames)
    check_spacing(rows, s)
    if s == 9:
        # Compare every original observable, including both seconds after release.
        with (hold.archive/f'{d}-{r}.csv').open(encoding='ascii') as f:
            old = list(csv.DictReader(f))
        assert len(old) == arrival(d)+end+1
        for i, row in enumerate(rows):
            for k, value in old[i].items():
                gap.near(row[k], float(value))
    return rows


def check_spacing(rows, s, *, first_frame=0):
    for i, row in enumerate(rows, first_frame):
        assert row['range_mm'] == s
        assert row['steps'] == (8 if i else 0) and row['retries'] == 0
        assert 0 < row['min_mm'] <= row['gap_min_mm'] <= 10
        assert all(row[k].is_integer() for k in peaks)
        assert 0 <= row['peak_pairs_1'] <= row['peak_pairs_6'] <= row['peak_pairs_8']
        assert 0 <= row['peak_gap_pairs_8'] <= row['peak_pairs_8']
        for k, limit, field in zip(peaks, (8, 8, 6, 1), ('min_mm', 'gap_min_mm', 'min_mm', 'min_mm')):
            if abs(row[field]-limit) > 1e-8:
                assert (row[field] < limit) == (row[k] > 0), (i, k)


def summary(data, parameter='range_mm'):
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    fields = ('water_N error_N bottom_N top_N contact_N density_N rms_mm_s '
              'layer_mm_s below_ml on_block_ml on_floor_ml').split()
    w.writerow(['direction', 'radius_mm', parameter, 'phase', 'first_frame', 'last_frame',
                'time_s', 'gap_mm', 'change_mm', 'velocity_mm_s', *fields, 'net_N',
                *minima, *peaks])
    for (d, r, s), rows in data.items():
        first = arrival(d)
        # Every interval excludes the preceding sample. Force is already
        # averaged over each frame, gap and velocity are endpoint values.
        windows = [('approach', 1, first), ('hold', first+1, first+release)]
        for t in (27, 60, 120, 180, 240, 300):
            windows.append(('held_200ms', first+t-11, first+t))
        windows.append(('held_1s', first+release-59, first+release))
        for t in (301, 312, 360, 420):
            windows.append(('free', first+release+1, first+t))
        windows.append(('free_last_1s', first+361, first+end))
        for phase, lo, hi in windows:
            part = rows[lo:hi+1]
            last = rows[hi]
            means = [fmean(a[k] for a in part) for k in fields]
            values = [(hi-first)/60, last['gap_mm'], last['gap_mm']-rows[lo-1]['gap_mm'],
                      last['velocity_mm_s'], *means, means[0]-gap.weight,
                      *(min(a[k] for a in part) for k in minima)]
            w.writerow([d, r/10, s, phase, lo, hi, *(f'{x:.8f}' for x in values),
                        *(int(max(a[k] for a in part)) for k in peaks)])
    return buf.getvalue()


def comparison(data, parameter='range_mm', variants=(9, 8)):
    """Separate support while held from actual travel after release."""
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    w.writerow([parameter, 'radius_mm', 'hold_window_s', 'down_N', 'up_N', 'direction_delta_N',
                'mean_abs_error_N', 'down_layer_mm_s', 'up_layer_mm_s',
                'down_shift_mm', 'up_shift_mm', 'final_separation_mm'])
    for s in variants:
        for r in gap.radii:
            for n in (12, 60):
                force, speed, shift = [], [], []
                for d in ('down', 'up'):
                    rows = data[d,r,s]
                    last = arrival(d)+release
                    held = rows[last-n+1:last+1]
                    force.append(fmean(row['water_N'] for row in held))
                    speed.append(fmean(row['layer_mm_s'] for row in held))
                    shift.append(rows[-1]['gap_mm']-rows[last]['gap_mm'])
                values = [*force, force[0]-force[1], fmean(abs(x-gap.buoyancy) for x in force),
                          *speed, *shift, abs(shift[0]-shift[1])]
                w.writerow([s, r/10, n/60, *(f'{x:.8f}' for x in values)])
    return buf.getvalue()


def audit(folder):
    data = {case: inspect(folder, *case) for case in cases}
    for d, r in hold.cases:
        short, control = data[d, r, 8], data[d, r, 9]
        assert all(v == control[0][k] for k, v in short[0].items() if k != 'range_mm')
        assert abs(short[2]['min_mm']-control[2]['min_mm']) > 1e-4
    # Paths have the same history through the short stop after arrival from above.
    for r in gap.radii:
        for s in (8, 9):
            count = arrival('down')+28
            assert data['down', r, s][:count] == data['up', r, s][:count]
    for report in (summary, comparison):
        path = folder/(report.__name__+'.csv')
        if folder == archive:
            assert path.read_text(encoding='ascii') == report(data), path
        else:
            path.write_text(report(data), encoding='ascii')
    n = sum(map(len, data.values()))
    print(f'{len(data)} trials, {n} samples, {(n-len(data))*8} substeps, {n//2} v36 matches')
    return data


def simulate(exe, folder, d, r, s, *args):
    subprocess.run([exe, folder/filename(d,r,s), str(r), d, 'initial', str(s), *args], check=True)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for case in cases:
            simulate(exe, folder, *case, '4')
            rows = inspect(folder, *case, frames=4)
            expected = inspect(archive, *case)
            for i, row in enumerate(rows):
                for k, value in row.items():
                    gap.near(value, expected[i][k])
        for invalid in (['7'], ['8', '0'], ['9', str(arrival('down')+end+1)]):
            result = subprocess.run([exe, folder/'bad.csv', '48', 'down', 'initial', *invalid])
            assert result.returncode == 2 and not (folder/'bad.csv').exists()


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
        exe = gap.compile_probe()
        runs.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda case: simulate(exe, runs, *case), cases))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
