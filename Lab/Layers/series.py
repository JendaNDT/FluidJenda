"""Reproduce the v33 staircase, extended rest and free filling measurements."""
import argparse
import csv
import io
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
build = repo/'build/layers'
runs = build/'series'
archive = repo/'docs/protokoly/vrstvy'
scans = {f'{d}-{r}-{w}': (d, r, w) for d in (15, 10) for r in (48, 38)
         for w in ((50, 100) if d == 15 else (50,))}
holds = {f'hold-{n}': (15, 48, 50, n, 144) for n in (14, 18)}
fills = {f'fill-{d}-{r}': (d, 756, 180, 480, 'half', r, 144)
         for d in (15, 10) for r in (48, 38)}
cases = scans | holds | fills
bins = [f'z{i}' for i in range(60)]


def generate():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release', '--parallel', '2',
                    '--target', 'LayerScan', 'FillRuns'], check=True)
    for name, params in cases.items():
        exe = 'FillRuns' if name in fills else 'LayerScan'
        exe += '.exe' if sys.platform == 'win32' else ''
        path = next(p/exe for p in (obj/'Release', obj) if (p/exe).is_file())
        subprocess.run([path, runs/(name+'.csv'), *map(str, params)], check=True)


def read(folder, name):
    with (folder/(name+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def near(a, b, where, tol=1e-6):
    if not abs(a-b) <= tol:
        raise ValueError(f'{where}: {a} differs from {b}')


def mean(rows, field):
    return fmean(r[field] for r in rows)


def validate_scan(name, rows, mm, radius, wall, steps=32, extra=0):
    last = 24+18*steps
    assert len(rows) == last+extra+1, name
    unit = mm**3*.001
    for i, r in enumerate(rows):
        at = (name, i)
        assert all(map(math.isfinite, r.values())), at
        assert r['frame'] == i and r['inside_ml'] == 0 and r['retries'] >= 0, at
        k, f = divmod(max(0, min(i, last)-24), 18)
        t = min(1, f/6)
        level = k+t*t*(3-2*t)
        base = 60-1.25*min(level, 32-level)
        near(r['base_mm'], base, at)
        near(r['volume_ml'], 9342, at)
        near(r['reference_N'], 9810*.15**2*(.009342-.33*.27*base/1000)/(.33*.27-.15**2), at)
        near(r['water_N'], sum(r[key+'_N'] for key in ('flat', 'corner', 'side', 'density')), at)
        assert r['min_gap_mm'] >= radius*.01*mm-1e-6, at
        assert 0 < r['inner_ml'] <= r['below_ml'] <= r['volume_ml'], at
        near(r['below_ml']/unit, round(r['below_ml']/unit), at)
        counts = [r[k] for k in bins]
        assert all(n.is_integer() and n >= 0 for n in counts), at
        near(sum(counts)*unit, r['inner_ml'], at)
        # Reconstruct the order parameter from 1 mm bins. The phase of
        # any centre differs from its bin midpoint by at most pi/mm.
        vector = 0j
        for z, n in enumerate(counts):
            if not n:
                continue
            assert z <= base-radius*.01*mm+1e-6 and z+1 >= .48*mm-1e-6, at
            theta = math.tau*(z+.5)/mm
            vector += n*complex(math.cos(theta), math.sin(theta))
        assert 0 <= r['order'] <= 1+1e-8, at
        near(abs(vector)/sum(counts), r['order'], at, math.pi/mm+1e-6)


def validate_fill(name, rows, mm, amount, flow, hz, wall, radius, extra):
    assert len(rows) == 343+extra, name
    for i, r in enumerate(rows):
        at = (name, i)
        assert all(map(math.isfinite, r.values())), at
        near(r['time_s'], i/60, at)
        near(r['particles']*mm**3*.001, 9342+r['delivered_ml'], at)
        near(r['pending_ml']+r['delivered_ml'], min(amount, max(0, i-30)*flow/60), at)
        near(r['inside_ml'], r['from_feed_ml']+r['from_bath_ml'], at)
        near(r['reserve_g'], 425-r['inside_ml'], at)
        assert 0 <= r['from_feed_ml'] <= r['delivered_ml']+1e-6 and 0 <= r['from_bath_ml'] <= 9342, at
        assert not i or r['delivered_ml'] >= rows[i-1]['delivered_ml'], at
        phi = math.radians(r['angle_deg'])
        assert r['base_mm']-75*abs(math.sin(phi)) >= mm-1e-6, at
        for side, sign in [('low', -1), ('high', 1)]:
            near(r[side+'_mm'], r['base_mm']+90*math.cos(phi)+sign*75*abs(math.sin(phi)), at)
    near(rows[-1]['delivered_ml'], amount, name)


def stops(name, rows):
    # Exclude the initial rest at 60. Each stroke has exactly one final window.
    for j in range(1, 33):
        frame = 24+18*j
        window = rows[frame-5:frame+1]
        height = rows[frame]['base_mm']
        assert all(x['base_mm'] == height for x in window)
        yield dict(case=name, frame=frame, direction='down' if j <= 16 else 'up',
                   base_mm=height, error_N=mean(window, 'water_N')-rows[frame]['reference_N'],
                   **{field: mean(window, field) for field in
                      ('water_N', 'reference_N', 'flat_N', 'corner_N', 'side_N', 'density_N',
                       'below_ml', 'inner_ml', 'order', 'rms_mm_s', 'min_gap_mm')})


def save(folder, filename, rows):
    buf = io.StringIO()
    writer = csv.DictWriter(buf, fieldnames=rows[0].keys(), lineterminator='\n')
    writer.writeheader()
    for r in rows:
        writer.writerow({k: f'{v:.6f}' if isinstance(v, float) else v for k, v in r.items()})
    path = folder/filename
    if folder == archive:
        assert path.read_text(encoding='ascii') == buf.getvalue(), filename
    else:
        path.write_text(buf.getvalue(), encoding='ascii')


def audit(folder):
    data = {}
    summary, profiles = [], []
    for name, params in cases.items():
        rows = data[name] = read(folder, name)
        if name in fills:
            validate_fill(name, rows, *params)
            continue
        validate_scan(name, rows, *params)
        if name in holds:
            length = 25+params[3]*18
            assert rows[:length] == data['15-48-50'][:length], name
            continue
        samples = list(stops(name, rows))
        summary.extend(samples)
        down = {s['base_mm']: s for s in samples[:16]}
        up = {s['base_mm']: s for s in samples[16:]}
        paired = sorted(down.keys() & up.keys())
        assert len(paired) == 15
        gaps = [down[h]['water_N']-up[h]['water_N'] for h in paired]
        peak = max(down.values(), key=lambda s: s['error_N'])
        profiles.append(dict(case=name, down_mean_error_N=mean(samples[:16], 'error_N'),
                             up_mean_error_N=mean(samples[16:], 'error_N'),
                             mae_N=fmean(abs(s['error_N']) for s in samples),
                             gap_N=fmean(gaps), max_gap_N=max(gaps),
                             max_gap_mm=paired[gaps.index(max(gaps))],
                             max_down_error_N=peak['error_N'], peak_mm=peak['base_mm']))
    if folder == archive:
        previous = read(archive.parent/'odpuzovani', 'base-756-0')
        assert len(previous) == 145
        for a, b in zip(previous, data['fill-15-48'][-145:]):
            for k in ('base_mm', 'angle_deg', 'stop_N'):
                near(a[k], b[k], 'v32')
            near(a['bath_ml'], b['from_bath_ml'], 'v32')
            near(a['feed_ml'], b['from_feed_ml'], 'v32')
    save(folder, 'summary.csv', summary)
    save(folder, 'profiles.csv', profiles)
    print(len(data), 'runs,', sum(map(len, data.values())), 'frames,', len(summary), 'stops')
    return data


def fresh(exe):
    with tempfile.TemporaryDirectory() as d:
        for radius in (38, 48):
            params = (15, radius, 50, 1, 6)
            name = str(radius)
            subprocess.run([exe, Path(d)/(name+'.csv'), *map(str, params)], check=True)
            rows = read(Path(d), name)
            validate_scan(name, rows, *params)
            near(rows[-1]['min_gap_mm'], 15*radius*.01, name)
            near(rows[-1]['base_mm'], 58.75, name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group()
    modes.add_argument('--fresh')
    modes.add_argument('--check', action='store_true')
    modes.add_argument('--audit', action='store_true')
    args = parser.parse_args()
    if args.fresh:
        fresh(args.fresh)
    else:
        if not args.audit and not args.check:
            generate()
        audit(archive if args.audit else runs)
