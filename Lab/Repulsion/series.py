"""Generate and independently validate the v32 separation experiments."""
import argparse
import csv
import io
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
build = repo/'build/repulsion'
runs = build/'series'
archive = repo/'docs/protokoly/odpuzovani'
previous = archive.parent/'cyklus'
rules = dict(base=(.42, .9), ten=(.042, .9), one=(.0042, .9), soft=(.001, .9),
             short=(.42, .8), off=(0., .9))
continuous = dict(initial=rules["short"], gentle=rules["one"])
scenarios = [(60, 0), (40, 0), (405, 0), (405, 800), (756, 0), (756, 800)]
reference = 9810*.15**2*(.009342-.33*.27*.05)/(.33*.27-.15**2)


def generate():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release',
                    '--target', 'RepulsionProbe'], check=True)
    name = 'RepulsionProbe'+('.exe' if sys.platform == 'win32' else '')
    exe = next(p/name for p in (obj/'Release', obj) if (p/name).is_file())
    for test in sorted(set(t for t, _ in scenarios)):
        subprocess.run([exe, runs, str(test), *rules], check=True)
        if test >= 100:
            for rule in continuous:
                subprocess.run([exe, runs, str(test), rule], check=True)


def read(folder, key):
    with (folder/(key+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in r.items()} for r in csv.DictReader(f)]


def near(a, b, where, tol=1e-6):
    if not abs(a-b) <= tol:
        raise ValueError(f'{where}: {a} differs from {b}')


def validate(key, rows, test, speed, rule):
    fixed = test < 100
    dose = 0 if fixed else test
    assert 1 < len(rows) <= 145, key
    for i, r in enumerate(rows):
        at = (key, i)
        assert all(map(math.isfinite, r.values())), at
        near(r['time_s'], i/60, at)
        near(r['volume_ml'], 9342+dose, at)
        assert (r['strength'], r['distance']) == (rules | continuous)[rule], at
        assert 0 < r['closest_mm'] <= 27 and r['peak_ratio'] > 0 and r['rms_mm_s'] >= 0, at
        unstable = r['closest_mm'] < 1.5 or r['rms_mm_s'] > 300
        assert unstable == (i == len(rows)-1 and len(rows) < 145), at
        assert 0 <= r['feed_ml'] <= dose and 0 <= r['bath_ml'] <= 9342, at
        assert 0 <= r['below_ml'] <= r['volume_ml']-r['feed_ml']-r['bath_ml'], at
        for field in ('feed_ml', 'bath_ml', 'below_ml'):
            n = r[field]/3.375
            near(n, round(n), at)
        if fixed:
            near(r['base_mm'], 50, at)
            near(r['water_N'], sum(r[k+'_N'] for k in ('flat', 'corner', 'side', 'density')), at)
            near(r['stop_N'], 0, at)
            near(r['bath_ml'], 0, at)
        else:
            assert r['base_mm']-75*abs(math.sin(math.radians(r['angle_deg']))) >= 15-1e-6, at
            if i:
                near(.06*1.6*(r['velocity_mm_s']-rows[i-1]['velocity_mm_s']),
                     r['water_N']+r['stop_N']-1.6*9.81, at)
    # The unmodified controls must replay v31 at every sampled instant.
    if rule == 'base':
        name = f'half-15-36-{test}' if fixed else f'push-{test}-{speed}'
        old = read(previous, name)[-145:]
        assert len(rows) == len(old) == 145
        for i, (a, b) in enumerate(zip(rows, old)):
            for field in ('base_mm', 'below_ml', 'volume_ml'):
                near(a[field], b[field], (key, i, field))
            if fixed and i:
                near(a['water_N'], b['force_N'], (key, i))
            if not fixed:
                for field in ('bath_ml', 'feed_ml', 'water_N', 'angle_deg'):
                    near(a[field], b[field], (key, i, field))


def mean(rows, field='water_N'):
    return fmean(r[field] for r in rows[-18:])


def audit(folder):
    data = {}
    out = io.StringIO()
    writer = csv.writer(out, lineterminator='\n')
    writer.writerow('rule,test,speed_mm_s,frames,status,min_mm,peak_ratio,end_base_mm,end_feed_ml,'
                    'end_bath_ml,delta_below_ml,mean_N,error_N,density_N,flat_N,corner_N,side_N'.split(','))
    for test, speed in scenarios:
        start = None
        for rule in (rules | continuous if test >= 100 and not speed else rules):
            key = f'{rule}-{test}-{speed}'
            rows = read(folder, key)
            validate(key, rows, test, speed, rule)
            initial = {k: v for k, v in rows[0].items() if k not in ('strength', 'distance')}
            if start is None:
                start = initial
            if rule not in continuous:
                assert initial == start, key
            end = rows[-1]
            data[key] = rows
            ok = len(rows) == 145
            metrics = [min(r['closest_mm'] for r in rows), max(r['peak_ratio'] for r in rows),
                       end['base_mm'], end['feed_ml'], end['bath_ml'], end['below_ml']-initial['below_ml']]
            if ok:
                metrics.append(mean(rows))
                if test < 100:
                    metrics.extend([mean(rows)-reference] + [mean(rows, k+'_N') for k in
                                                           ('density', 'flat', 'corner', 'side')])
            writer.writerow([rule, test, speed, len(rows), 'ok' if ok else 'stopped',
                             *[f'{x:.6f}' for x in metrics], *['']*(12-len(metrics))])
    if folder == archive:
        assert (folder/'summary.csv').read_text(encoding='ascii') == out.getvalue()
    else:
        (folder/'summary.csv').write_text(out.getvalue(), encoding='ascii')
    print(len(data), 'runs,', sum(map(len, data.values())), 'samples,',
          sum(len(r) < 145 for r in data.values()), 'early stops')
    return data


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--audit', action='store_true')
    mode.add_argument('--check', action='store_true')
    args = parser.parse_args()
    if not args.audit and not args.check:
        generate()
    audit(archive if args.audit else runs)
