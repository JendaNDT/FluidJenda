"""Reproduce the paired descent, ascent, stationary and impulse tests."""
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
build = repo/'build/cycle'
runs = build/'series'
archive = repo/'docs/protokoly/cyklus'
# leg = duration of one stroke in frames at 60 Hz
pairs = {}
cycles = {}
for mm, wall in ((15, 'half'), (15, 'kernel'), (10, 'half')):
    for leg in (12, 36):
        for restart in (('keep', 'reset', 'zero') if mm == 15 else ('keep',)):
            prefix = '' if restart == 'keep' else restart+'-'
            pair = f'{prefix}{wall}-{mm}-{leg}'
            pairs[pair] = (pair+'-60', pair+'-40')
            for turn in (40, 60):
                cycles[f'{pair}-{turn}'] = (mm, turn, leg, wall, restart)
    if mm == 15:
        cycles[f'{wall}-15-36-50'] = (15, 50, 36, wall, 'keep')
doses = (405, 540, 756)
speeds = (0, 150, 400, 800)
pushes = {f'push-{dose}-{speed}': (dose, speed) for dose in doses for speed in speeds}


def measure():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release', '--parallel', '2',
                    '--target', 'CycleRuns', 'NudgeRuns'], check=True)

    def exe(name):
        name += '.exe' if sys.platform == 'win32' else ''
        return next(p/name for p in (obj/'Release', obj) if (p/name).is_file())

    for key, params in cycles.items():
        subprocess.run([exe('CycleRuns'), runs/(key+'.csv'), *map(str, params)], check=True)
    for dose in doses:
        subprocess.run([exe('NudgeRuns'), runs, str(dose)], check=True)


def read(folder, name):
    with (folder/(name+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]


def mean(rows, field='force_N'):
    return fmean(r[field] for r in rows)


def near(a, b, where, tol=1e-6):
    if not abs(a-b) <= tol:
        raise ValueError(f'{where}: {a} differs from {b}')


def validate_cycle(name, rows, params):
    mm, turn, leg, wall, restart = params
    back = 48+2*leg
    assert len(rows) == back+145, name
    for i, r in enumerate(rows):
        at = (name, i)
        assert all(map(math.isfinite, r.values())), at
        near(r['time_s'], i/60, at)
        t = i/24 if i < 36 else min((i-36)/leg, (back-i)/leg)
        s = min(1, max(0, t))
        h = (60 if i < 36 else 50)+(-10 if i < 36 else turn-50)*s*s*(3-2*s)
        near(r['base_mm'], h, at)
        near(r['velocity_mm_s'], (h-rows[i-1]['base_mm'])*60 if i else 0, at)
        near(r['volume_ml'], 9342, at)
        near(r['inside_ml'], 0, at)
        near(r['force_N'], r['density_N']+r['contact_N'], at)
        near(r['reference_N'], .00981*22.5*(9342-89.1*h)/(89.1-22.5), at)
        assert 0 < r['core_ml'] <= r['below_ml'] < 9342, at
        for key in ('core_ml', 'below_ml'):
            n = r[key]*1000/mm**3
            near(n, round(n), at)
    # Match the two strokes by interval midpoint at equal absolute
    # speed and displacement, excluding stationary intervals.
    outward = rows[37:37+leg]
    returning = rows[49+leg:49+2*leg]
    for a, b in zip(outward, reversed(returning)):
        near(a['velocity_mm_s'], -b['velocity_mm_s'], name)
        near(a['base_mm']-a['velocity_mm_s']/120, b['base_mm']-b['velocity_mm_s']/120, name)
    down, up = (outward, returning) if turn < 50 else (returning, outward)
    # Work in mJ from average force (N) times downward displacement (mm).
    work = -sum(r['force_N']*r['velocity_mm_s']/60 for r in outward+returning)
    return (mean(down), mean(up), work, mean(rows[back+1:back+19]), mean(rows[back+19:back+37]),
            mean(rows[-18:]), mean(rows[-18:], 'density_N'), mean(rows[-18:], 'contact_N'),
            mean(rows[-18:], 'below_ml'), mean(rows[-18:], 'rms_mm_s'))


def validate_push(name, rows, dose, speed):
    assert len(rows) == 145, name
    for i, r in enumerate(rows):
        at = (name, i)
        assert all(map(math.isfinite, r.values())), at
        near(r['time_s'], i/60, at)
        near(r['volume_ml'], 9342+dose, at)
        near(r['inside_ml'], r['bath_ml']+r['feed_ml'], at)
        assert 0 <= r['feed_ml'] <= dose and 0 <= r['bath_ml'] <= 9342, at
        for k in ('bath_ml', 'feed_ml', 'below_ml'):
            near(r[k]/3.375, round(r[k]/3.375), at)
        phi = math.radians(r['angle_deg'])
        near(r['low_mm'], r['base_mm']+90*math.cos(phi)-75*abs(math.sin(phi)), at)
        assert r['base_mm']-75*abs(math.sin(phi)) >= 15-1e-6, at
        if i:
            a = rows[i-1]
            near((r['velocity_mm_s']-a['velocity_mm_s'])*.06*1.6,
                 r['water_N']+r['stop_N']-1.6*9.81, at)
            if a['first_entry_s'] >= 0:
                near(r['first_entry_s'], a['first_entry_s'], at)
            elif r['first_entry_s'] != -1:
                assert a['time_s'] < r['first_entry_s'] <= r['time_s']+1e-8, at
        assert not r['bath_ml'] or r['first_entry_s'] >= 0, at
    near(rows[0]['inside_ml'], dose, name)
    near(rows[0]['first_entry_s'], -1, name)
    end = rows[-1]
    return (dose, speed, speed*.001*1.6, rows[0]['base_mm'], end['base_mm'], end['first_entry_s'],
            max(v['bath_ml'] for v in rows), end['bath_ml'], end['feed_ml'],
            min(v['lip_gap_mm'] for v in rows), max(v['stop_N'] for v in rows))


def table(header, items):
    stream = io.StringIO()
    out = csv.writer(stream, lineterminator='\n')
    out.writerow(header.split(','))
    for key, values in items.items():
        out.writerow([key, *(round(x, 6) if isinstance(x, float) else x for x in values)])
    return stream.getvalue()


def audit(folder):
    data = {n: read(folder, n) for n in [*cycles, *pushes]}
    summary = {k: validate_cycle(k, data[k], spec) for k, spec in cycles.items()}
    for key, (_, _, leg, _, restart) in cycles.items():
        if restart != 'keep':
            n = 49+2*leg
            assert data[key][:n] == data[key.split('-', 1)[1]][:n], key
    differences = {}
    for pair, (down, up) in pairs.items():
        assert data[down][:37] == data[up][:37], pair
        a, b = summary[down], summary[up]
        gap = a[5]-b[5]
        near(gap, (a[6]-b[6])+(a[7]-b[7]), pair)
        differences[pair] = (a[3]-b[3], a[4]-b[4], a[5], b[5], gap, a[6]-b[6], a[7]-b[7])
    # The stationary control has no downstroke or upstroke.
    for key, (_, turn, *_) in cycles.items():
        if turn == 50:
            summary[key] = ('', '', '')+summary[key][3:]
    impacts = {}
    for k, (dose, speed) in pushes.items():
        impacts[k] = validate_push(k, data[k], dose, speed)
        start = data[f'push-{dose}-0'][0]
        for field in start:
            near(data[k][0][field], start[field]-(speed if field == 'velocity_mm_s' else 0), (k, field))
    print(len(data), 'runs,', sum(map(len, data.values())), 'samples checked')
    return {
        'summary': table('case,down_N,up_N,work_mJ,first_N,after_0_6_N,last_N,density_N,contact_N,below_ml,rms_mm_s', summary),
        'pairs': table('pair,gap_0_3_N,gap_0_6_N,down_last_N,up_last_N,gap_last_N,density_gap_N,contact_gap_N', differences),
        'impacts': table('case,dose_ml,speed_mm_s,impulse_Ns,base_start_mm,base_end_mm,entry_s,peak_bath_ml,final_bath_ml,final_feed_ml,min_lip_gap_mm,max_stop_N', impacts)
    }


def fresh(executable):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        states = []
        for turn in (40, 60):
            params = (15, turn, 12, 'half', 'keep')
            key = str(turn)
            subprocess.run([executable, folder/(key+'.csv'), *map(str, params)], check=True)
            rows = read(folder, key)
            values = validate_cycle(key, rows, params)
            assert values[0] > values[1] and values[2] > 0
            states.append(rows)
        assert states[0][:37] == states[1][:37]


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    mode = args.add_mutually_exclusive_group()
    mode.add_argument('--audit', action='store_true', help='check the committed measurements')
    mode.add_argument('--check', action='store_true', help='summarize the existing local runs')
    mode.add_argument('--fresh', type=Path, help='replay a pair using CycleRuns')
    options = args.parse_args()
    if not __debug__:
        args.error('assertions must be enabled')
    if options.fresh:
        fresh(options.fresh.resolve())
    elif options.audit:
        for name, result in audit(archive).items():
            assert (archive/(name+'.csv')).read_text(encoding='ascii') == result, name
    else:
        if not options.check:
            measure()
        for name, result in audit(runs).items():
            (runs/(name+'.csv')).write_text(result, encoding='ascii')
