"""Audit each trip against the simultaneous wheel samples, hydrograph and other grids."""
import argparse
import csv
from itertools import combinations, groupby
import math
from pathlib import Path

from CompareGrids import check, write

GRIDS = ('coarse', 'parent', 'fine')
LIMITS = (20, 30)
WHEELS = ('fl_m', 'fr_m', 'rl_m', 'rr_m')
N = 601
LENGTH = 120
ROOT = Path(__file__).parent


def read(path):
    with path.open(encoding='utf-8', newline='') as source:
        for record in csv.DictReader(source):
            name = record.pop('grid')
            numbers = {k: float(v) for k, v in record.items()}
            check(name in GRIDS and all(map(math.isfinite, numbers.values())), 'bad grid or value')
            yield dict(grid=name, **numbers)


def water(path, fixed):
    def reference(name):
        with (ROOT/name).open(encoding='utf-8', newline='') as src:
            return list(csv.DictReader(src))

    old, bed = reference('FordTrace.csv'), reference('BedTrace.csv')
    check(len(old) == len(bed) == N, 'incomplete reference')
    rows = iter(read(path/'wave.csv'))
    data = {}
    for grid in GRIDS:
        closed = [False, False]
        below = [None, None]
        volume = steps = 0
        for t in range(N+LENGTH):
            row = next(rows, None)
            check(row and row['grid'] == grid and row['tick'] == t, 'missing or reordered wave')
            h = row['B_m']
            check(h >= 0 and row['bank_m'] == 0, 'invalid depth or wet bank')
            check(row['steps'] > steps if t else row['steps'] == 0, 'stalled step')
            steps = row['steps']
            if fixed:
                check(steps == 25*t, 'fixed steps changed')
            q = float(old[t]['Q_m3_s']) if t < N else 0
            check(row['Q_m3_s'] == q, 'changed forcing')
            if t < N:
                expected = ([bed[t]['fixed250_m'], bed[t]['parent_fixed_m'], bed[t]['fixed125_m']]
                            if fixed else [old[t]['B_250mm_m'], bed[t]['parent_m'], old[t]['B_125mm_m']])
                check(abs(h-float(expected[GRIDS.index(grid)])) < 1e-9, 'changed ford reference')
            volume += .1*q
            check(abs(row['added_m3']-volume) < 1e-7 and
                  abs(row['stored_m3']+row['out_m3']-volume) < 1e-7, 'water budget')
            for i, limit in enumerate(LIMITS):
                if h >= limit/100:
                    closed[i] = True
                if not closed[i] or h >= limit/100-.03:
                    below[i] = None
                elif below[i] is None:
                    below[i] = t
                elif t-below[i] >= 20:
                    closed[i], below[i] = False, None
                check(row[f'closed{limit}'] == closed[i], 'wrong route timer')
            data[grid, t] = row
    check(next(rows, None) is None, 'extra wave')
    return data


def key(row):
    return row['grid'], row['limit_cm'], row['start_tick']


def audit(trip, samples, wave):
    grid, limit, start = key(trip)
    first, last = samples[0], samples[-1]
    end = last['time_s']
    check(trip['closed'] == wave[grid, start][f'closed{int(limit)}'], 'wrong state at departure')
    check(first['time_s'] == start*.1 and end == trip['end_s'] and
          end <= (start+LENGTH)*.1 and last['y_m'] == trip['end_y_m'], 'bad endpoints')
    # Every tenth, plus the exact stop and the first maximum for each wheel.
    previous = -1
    tick = int(start)
    peak = 0
    peak_time, wheel = start*.1, 0
    maxima = [0.]*4
    for s in samples:
        time = s['time_s']
        check(previous < time and abs(s['y_m']-(8+4*(time-start*.1))) < 1e-8, 'vehicle position')
        previous = time
        if time == tick*.1:
            tick += 1
        for k, column in enumerate(WHEELS):
            h = s[column]
            check(h >= 0, 'negative wheel depth')
            maxima[k] = max(maxima[k], h)
            if h > peak:
                peak, peak_time, wheel = h, time, k
        check(time == end or peak < limit/100, 'continued after threshold')
    check(tick*.1 > end and len(samples) <= tick-start+5, 'missing tick or extra samples')
    stopped = peak >= limit/100
    check(trip['stopped'] == stopped and (stopped or (end == (start+LENGTH)*.1 and last['y_m'] == 56)),
          'incorrect trip outcome')
    check(trip['peak_m'] == peak and trip['peak_s'] == peak_time and trip['wheel'] == wheel and
          maxima == [trip[k] for k in WHEELS], 'wrong maximum or limiting wheel')
    last_tick = tick-1
    count = 1+wave[grid, last_tick]['steps']-wave[grid, start]['steps']
    if end == last_tick*.1:
        check(trip['readings'] == count, 'missing solver sample')
    else:
        check(count < trip['readings'] < count+wave[grid, tick]['steps']-wave[grid, last_tick]['steps'],
              'invalid partial tick')
    critical = next(s for s in samples if s['time_s'] == peak_time)
    return dict(trip, **{'at_'+k: critical[k] for k in WHEELS})


def load(path, fixed=False):
    waves = water(path, fixed)
    trips = iter(read(path/'trips.csv'))
    wheel_groups = groupby(read(path/'wheels.csv'), key)
    result = {}
    for grid in GRIDS:
        for t in range(N):
            for limit in LIMITS:
                expected = grid, limit, t
                trip = next(trips, None)
                sample_key, samples = next(wheel_groups, (None, None))
                check(trip and key(trip) == sample_key == expected, f'missing or reordered run {expected}')
                result[expected] = audit(trip, list(samples), waves)
            low, high = (result[grid, limit, t] for limit in LIMITS)
            check(low['end_s'] <= high['end_s'] and low['stopped'] >= high['stopped'],
                  'high profile stopped earlier')
    check(next(trips, None) is None and next(wheel_groups, None) is None, 'extra drive')
    return result


def summarize(data, mode, grid, limit):
    rows = [data[grid, limit, t] for t in range(N)]
    switches = [i/10 for i in range(1, N) if rows[i]['stopped'] != rows[i-1]['stopped']]
    return dict(mode=mode, grid=grid, limit_cm=limit, runs=N,
                passed=sum(not r['stopped'] for r in rows), stopped=sum(r['stopped'] for r in rows),
                first_pass_s=next((i/10 for i, r in enumerate(rows) if not r['stopped']), ''),
                switches_s='|'.join(map(str, switches)),
                open_stopped=sum(not r['closed'] and r['stopped'] for r in rows),
                closed_passed=sum(r['closed'] and not r['stopped'] for r in rows),
                readings=sum(r['readings'] for r in rows))


def compare(a, b, mode, first, second, limit):
    pairs = [(a[first, limit, t], b[second, limit, t]) for t in range(N)]
    differences = [i/10 for i, (x, y) in enumerate(pairs) if x['stopped'] != y['stopped']]
    return dict(mode=mode, grid_a=first, grid_b=second, limit_cm=limit, runs=N,
                outcome_changes=len(differences), starts_s='|'.join(map(str, differences)),
                passed_a_only=sum(x['stopped'] < y['stopped'] for x, y in pairs),
                passed_b_only=sum(x['stopped'] > y['stopped'] for x, y in pairs),
                route_changes=sum(x['closed'] != y['closed'] for x, y in pairs),
                route_only=sum(x['closed'] != y['closed'] and x['stopped'] == y['stopped'] for x, y in pairs))


def baseline(report):
    """Regress decisions and individual wheel measurements against the committed run."""
    for name in ('DriveSummary.csv', 'DriveComparison.csv'):
        with (ROOT/name).open(encoding='utf-8') as original, (report/name).open(encoding='utf-8') as actual:
            check(original.read() == actual.read(), f'changed drive results in {name}')
    expected = list(read(ROOT/'DriveTrace.csv'))
    observed = list(read(report/'DriveTrace.csv'))
    check(len(expected) == len(observed), 'changed trace length')
    for a, b in zip(expected, observed):
        for field in a:
            if field.endswith(('_m', '_s')):
                check(abs(a[field]-b[field]) <= 1e-7, f'changed {field} at {key(a)}')
            else:
                check(a[field] == b[field], f'changed {field} at {key(a)}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('adaptive', type=Path)
    parser.add_argument('fixed', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--check', action='store_true', help='also compare against committed results')
    args = parser.parse_args()
    if args.check and args.out.resolve() == ROOT.resolve():
        parser.error('write the check into a separate directory')
    runs = {'adaptive': load(args.adaptive), 'fixed': load(args.fixed, True)}
    summary = [summarize(data, mode, g, limit) for mode, data in runs.items()
               for g in GRIDS for limit in LIMITS]
    deltas = [compare(data, data, mode, a, b, limit) for mode, data in runs.items()
              for a, b in combinations(GRIDS, 2) for limit in LIMITS]
    deltas += [compare(runs['adaptive'], runs['fixed'], 'adaptive_vs_fixed', g, g, limit)
               for g in GRIDS for limit in LIMITS]
    args.out.mkdir(exist_ok=True, parents=True)
    write(args.out/'DriveSummary.csv', summary)
    write(args.out/'DriveComparison.csv', deltas)
    write(args.out/'DriveTrace.csv', list(runs['adaptive'].values()))
    if args.check:
        baseline(args.out)
    print(f'Verified {len(runs["adaptive"])} drives per mode, including all four wheel maxima.')


if __name__ == '__main__':
    main()
