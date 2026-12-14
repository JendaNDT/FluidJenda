"""Check FordRuns output and build the compact reference tables used on the phone."""
import argparse
import csv
import math
from pathlib import Path
from statistics import median

from CompareGrids import check, write

GRIDS = (.5, .25, .125)
CASES = {('full', .25): (128, 64, 1),
         ('extended', .25): (92, 40, 1), ('extended', .125): (92, 40, 1),
         **{('local', dx): (60, 32, 3) for dx in GRIDS}}


def read(path, cases=CASES):
    runs = {(name, dx, rep): [] for (name, dx), (_, _, n) in cases.items() for rep in range(1, n+1)}
    with path.open(encoding='utf-8', newline='') as source:
        for record in csv.DictReader(source):
            name = record.pop('domain')
            row = {k: float(v) for k, v in record.items()}
            key = name, row['dx_m'], row['run']
            check(key in runs and all(map(math.isfinite, row.values())), f'invalid record {key}')
            runs[key].append(row)
    for (name, dx, rep), rows in runs.items():
        check(len(rows) == 601, f'incomplete {name} {dx} pass {rep}')
    forcing = next(iter(runs.values()))
    for (name, dx, rep), rows in runs.items():
        width, height, _ = cases[name, dx]
        expected = 0
        for t, r in enumerate(rows):
            check((r['nx']*dx, r['ny']*dx) == (width, height) and r['tick'] == t, 'geometry or time')
            check(r['Q_m3_s'] == forcing[t]['Q_m3_s'], 'different inflow')
            check(r['Q_m3_s'] > 0 if 0 < t <= 200 else r['Q_m3_s'] == 0, 'inflow timeline')
            expected += .1*r['Q_m3_s']
            check(abs(r['added_m3']-expected) < 1e-7, 'source accounting')
            check(abs(r['storage_change_m3']+r['out_m3']-expected) < 1e-7, 'global budget')
            imbalance = abs(r['storage_change_m3']+r['out_m3']-r['added_m3'])
            check(0 <= r['budget_error_m3'] < 1e-7 and abs(imbalance-r['budget_error_m3']) < 1e-12,
                  'inconsistent budget error')
            check(r['bank_m'] == 0 and r['B_m'] >= 0 and 0 <= r['section_error_m3'] < 1e-7,
                  'wet lateral boundary or section imbalance')
            if name == 'full':
                check(r['section_m3'] == 0, 'leaking dam')
            if t:
                check(r['elapsed_ns'] > 0 and r['steps'] > rows[t-1]['steps'], 'invalid step')
            first = runs[name, dx, 1][t]
            check(all(r[k] == first[k] for k in r if k not in ('run', 'elapsed_ns')), 'replay mismatch')
    return runs


def transitions(rows, limit, depth='B_m'):
    """Independently verify the first *uninterrupted* spell below the lower threshold."""
    closed, start, events = False, None, []
    for t, row in enumerate(rows):
        if row[depth] >= limit/100 and not closed:
            closed = True
            events.append(t)
        if not closed or row[depth] >= limit/100 - .03:
            start = None
        elif start is None:
            start = t
        elif t-start >= 20:
            events.extend([start, t])
            start, closed = None, False
        if depth == 'B_m':
            check(closed == row[f'closed{limit}'], f'wrong decision at {t}')
            check(abs(row[f'clear{limit}_s']-(-1 if start is None else start/10)) < 1e-9,
                  f'wrong timer at {t}')
    check(len(events) == 3, 'expected a single closure and recovery')
    return {f'{event}{limit}_s': t/10 for event, t in zip(('close', 'below', 'open'), events)}


def summarize(runs, name, dx, cases=CASES):
    rows = runs[name, dx, 1]
    peak = max(rows, key=lambda x: x['B_m'])
    _, _, n = cases[name, dx]
    times = [sum(r['elapsed_ns'] for r in runs[name, dx, rep])/1e9 for rep in range(1, n+1)]
    # The full case gauges the dam section. Only cropped runs gauge the x=65 section.
    last = rows[-1]
    result = dict(domain=name, dx_m=dx, cells=int(last['nx']*last['ny']), steps=int(last['steps']),
                  input_m3=last['added_m3'], out_m3=last['out_m3'], storage_m3=last['storage_change_m3'],
                  through_ford_m3=last['section_m3'] if name != 'full' else '',
                  max_error_m3=max(r['budget_error_m3'] for r in rows),
                  max_ford_error_m3=max(r['section_error_m3'] for r in rows) if name != 'full' else '',
                  arrival_s=next(r['tick']/10 for r in rows if r['B_m'] >= .02),
                  peak_m=peak['B_m'], peak_s=peak['tick']/10)
    for threshold in (20, 30):
        result.update(transitions(rows, threshold))
    result.update(runs=n, time_s=median(times))
    return result


def compare(runs, candidate, dx, reference, other_dx, *, boundary=False):
    a, b = runs[candidate, dx, 1], runs[reference, other_dx, 1]
    gap = [abs(x['B_m']-y['B_m']) for x, y in zip(a, b)]
    result = dict(domain=candidate, dx_m=dx, reference=reference, ref_dx_m=other_dx,
                  max_gap_mm=1000*max(gap), mean_gap_mm=1000*sum(gap[1:])/600)
    for threshold in (20, 30):
        key = f'closed{threshold}'
        status = [(x[key], y[key]) for x, y in zip(a[:-1], b[:-1])]
        result[f'open_vs_closed{threshold}_s'] = sum(x < y for x, y in status)/10
        result[f'closed_vs_open{threshold}_s'] = sum(x > y for x, y in status)/10
        if boundary:
            check(max(gap) <= .001 and all(x[key] == y[key] and x[f'clear{threshold}_s'] ==
                  y[f'clear{threshold}_s'] for x, y in zip(a, b)), 'boundary changed the answer')
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('raw', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    runs = read(args.raw)
    summary = [summarize(runs, *key) for key in CASES]
    checks = [compare(runs, 'local', .25, 'full', .25, boundary=True),
              compare(runs, 'extended', .25, 'full', .25, boundary=True),
              compare(runs, 'local', .125, 'extended', .125, boundary=True),
              compare(runs, 'local', .5, 'local', .25),
              compare(runs, 'local', .5, 'local', .125),
              compare(runs, 'local', .25, 'local', .125)]
    curve = [dict(tick=t, Q_m3_s=format(runs['full', .25, 1][t]['Q_m3_s'], '.17g'), **{f'B_{int(1000*dx)}mm_m': runs['local', dx, 1][t]['B_m']
                           for dx in GRIDS}) for t in range(601)]
    args.out.mkdir(exist_ok=True, parents=True)
    write(args.out/'FordSummary.csv', summary)
    write(args.out/'FordComparison.csv', checks)
    write(args.out/'FordTrace.csv', curve)
    print(f'Verified {len(runs)} runs, 601 readings each. Wrote summaries and mobile traces.')


if __name__ == '__main__':
    main()
