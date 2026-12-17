"""Move the floor 30 mm below the v39 floor without changing immersion."""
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
from Lab.Initial import series as initial

hold, gap = initial.hold, initial.gap
arrival, release, end = hold.arrival, hold.release, hold.end
build = repo/'build/depth'
runs = build/'series'
archive = repo/'docs/protokoly/hloubka'
depths = (0, 30)
cases = [(d, r, lift) for d, r in hold.cases for lift in depths]


def source(folder, d, r, lift):
    if lift:
        return folder/f'{d}-{r}.csv'
    return initial.archive/initial.filename(d, r, 9)


def check_cover(row, lift):
    # Volume-derived surface elevation (mm). The side band is an
    # independent estimate which can fluctuate with the local flow.
    surface = (row['total_ml']+2025)/89.1
    gap.near(surface, 140+lift)
    row['cover_mm'] = surface-row['gap_mm']-90
    row['side_cover_mm'] = row['far_mm']-row['gap_mm']-90
    assert row['side_cover_mm'] > 0
    row['shift_mm'] = row['gap_mm']-(17.5+lift)
    gap.near(row['top_N']-row['top_error_N'], 9.81*gap.area*row['cover_mm'])


def inspect(path, d, r, lift, frames=None, *, mass_kg=gap.mass):
    assert lift in depths
    rows = hold.inspect(path, d, r, frames, layers=lift//10, mass_kg=mass_kg)
    initial.check_spacing(rows, 9)
    for row in rows:
        check_cover(row, lift)
    return rows


def match_controls(path, d, r, frames=None):
    actual = inspect(path, d, r, 0, frames)
    stored = inspect(source(archive,d,r,0), d, r, 0)
    for i, row in enumerate(actual):
        for k, value in stored[i].items():
            gap.near(row[k], value)
    return actual


def compare_pair(shallow, deep, d):
    assert len(shallow) == len(deep)
    for i, (a, b) in enumerate(zip(shallow, deep)):
        gap.near(b['total_ml']-a['total_ml'], 2673)
        if i <= arrival(d)+release:
            gap.near(a['cover_mm'], b['cover_mm'])
            gap.near(a['shift_mm'], b['shift_mm'])
            gap.near(b['gap_mm']-a['gap_mm'], 30)
    assert deep[0]['below_ml']-shallow[0]['below_ml'] == 675
    assert deep[0]['above_ml'] == shallow[0]['above_ml']


def faces(data):
    """Compare the two vertical contributions at matched hydrostatic heads."""
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    fields = ('bottom_N top_N water_N bottom_error_N top_error_N error_N contact_N density_N '
              'layer_mm_s below_ml side_cover_mm').split()
    w.writerow(['direction', 'radius_mm', 'floor_drop_mm', 'window_s', *fields,
                'first_shift_mm', 'final_shift_mm', 'final_gap_mm', 'last_second_N',
                'last_second_shift_mm', 'last_half_s_shift_mm', 'final_velocity_mm_s'])
    for (d, r, lift), rows in data.items():
        last = arrival(d)+release
        for n in (12,60):
            part = rows[last-n+1:last+1]
            values = [fmean(a[k] for a in part) for k in fields]
            values.extend((rows[last+1]['shift_mm'], rows[-1]['shift_mm'], rows[-1]['gap_mm'],
                           fmean(a['water_N'] for a in rows[-60:]),
                           rows[-1]['gap_mm']-rows[-61]['gap_mm'],
                           rows[-1]['gap_mm']-rows[-31]['gap_mm'], rows[-1]['velocity_mm_s']))
            w.writerow([d, r/10, lift, n/60, *(f'{x:.8f}' for x in values)])
    return buf.getvalue()


def audit(folder):
    data = {case: inspect(source(folder,*case), *case) for case in cases}
    for d, r in hold.cases:
        compare_pair(data[d,r,0], data[d,r,30], d)
    count = arrival('down')+28
    for r in gap.radii:
        for lift in depths:
            assert data['down',r,lift][:count] == data['up',r,lift][:count]
    reports = {'comparison': initial.comparison(data, 'floor_drop_mm', depths),
               'summary': initial.summary(data, 'floor_drop_mm'), 'faces': faces(data)}
    for name, result in reports.items():
        path = folder/(name+'.csv')
        if folder == archive:
            assert path.read_text(encoding='ascii') == result, path
        else:
            path.write_text(result, encoding='ascii')
    n = sum(len(rows) for (d,r,lift), rows in data.items() if lift)
    print(f'{n} deep samples, {(n-4)*8} new steps, {n} controls from v39')
    return data


def simulate(exe, path, d, r, lift, *args):
    subprocess.run([exe, path, str(r), d, 'depth', str(lift), *args], check=True)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/'trial.csv'
        for d,r in hold.cases:
            simulate(exe,path,d,r,0,'4')
            shallow = match_controls(path,d,r,4)
            simulate(exe,path,d,r,30,'4')
            deep = inspect(path,d,r,30,4)
            compare_pair(shallow,deep,d)
            expected = inspect(source(archive,d,r,30),d,r,30)
            for i, row in enumerate(deep):
                for k, value in row.items():
                    gap.near(value, expected[i][k])
        for invalid in ([], ['10'], ['30','0'], ['30','5bad'], ['0',str(arrival('down')+end+1)]):
            bad = Path(tmp)/'bad.csv'
            result = subprocess.run([exe, bad, '48', 'down', 'depth', *invalid])
            assert result.returncode == 2 and not bad.exists()


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    group.add_argument('--controls', action='store_true', help='also recompute all four v39 controls')
    args = parser.parse_args()
    if args.fresh:
        fresh(args.fresh.resolve())
        return
    if not (args.check or args.audit):
        exe = gap.compile_probe()
        runs.mkdir(parents=True, exist_ok=True)

        def run(case):
            d,r = case
            simulate(exe,source(runs,d,r,30),d,r,30)
            if args.controls:
                path = runs/f'control-{d}-{r}.csv'
                simulate(exe,path,d,r,0)
                match_controls(path,d,r)

        # Alternate long and short approaches on the two worker threads.
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run, [('up',48),('down',48),('up',38),('down',38)]))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
