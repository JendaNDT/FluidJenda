"""Summarise three ValleyRuns --measure passes. Only Python's standard library is needed."""
import argparse
import csv
import math
from pathlib import Path
from statistics import median

CASES = ('closed', 'pulse20', 'breach')
GRIDS = (1, .5, .25)
ROUTES = ('B20', 'C20', 'B30', 'C30')


def check(ok, message):
    if not ok:
        raise ValueError(message)


def groups(path, length):
    data = {(case, dx): [] for case in CASES for dx in GRIDS}
    with path.open(newline='', encoding='utf-8') as file:
        for record in csv.DictReader(file):
            key = record.pop('case'), float(record.pop('dx_m'))
            row = {name: float(value) for name, value in record.items()}
            check(all(map(math.isfinite, row.values())), f'{path}: non-finite value in {key}')
            data[key].append(row)
    for key, rows in data.items():
        check(len(rows) == length, f'{path}: incomplete {key}')
    return data


def decisions(rows, route, linear=False):
    """Independent 0.1 s hysteresis replay. A tick's decision applies until the next sample."""
    column = route[0] + ('_linear_m' if linear else '_m')
    threshold = int(route[1:]) / 100
    closed, clear_from = False, None
    status = []
    for tick, sample in enumerate(rows):
        depth = sample[column]
        if depth >= threshold:
            closed = True
        if not closed or depth >= threshold - .03:
            clear_from = None
        elif clear_from is None:
            clear_from = tick
        elif tick - clear_from >= 20:
            closed, clear_from = False, None
        if not linear:
            check(sample[route] == closed, f'{route}: C++ decision mismatch at tick {tick}')
        status.append(closed)
    return status


def changes(status):
    return [t / 10 for t in range(1, len(status)) if status[t] != status[t-1]]


def intervals(status):
    events = changes(status)
    return '|'.join(f'{v:.1f}' for v in events)


def routes(case, dx, rows, ref):
    for route in ROUTES:
        observed = decisions(rows, route)
        reference = decisions(ref, route)
        pairs = list(zip(observed[:-1], reference[:-1]))
        yield dict(case=case, dx_m=dx, route=route, transitions_s=intervals(observed),
                   changes=len(changes(observed)), closed_s=sum(observed[:-1])/10,
                   open_vs_closed_s=sum(not a and b for a, b in pairs)/10,
                   closed_vs_open_s=sum(a and not b for a, b in pairs)/10, missing_s=0,
                   linear_transitions_s=intervals(decisions(rows, route, linear=True)))


def physics(case, dx, rows, ref):
    for i, row in enumerate(rows):
        check(row['t_s'] == i/10 and row['opening'] == (case == 'pulse20' and i < 200)
              and row['breach_start_s'] == (0 if case == 'breach' else -1), 'scenario timeline')
        check(0 <= row['wet_m2'] <= 92*64 and min(row['B_m'], row['C_m'], row['out_m3']) >= 0,
              'invalid wet area or depth')
        check(0 <= row['error_m3'] < 1e-7 and 0 <= row['reservoir_error_m3'] < 1e-7,
              'water budget')
        if i:
            check(abs(.1*row['Q_m3_s'] - row['crossed_m3'] + rows[i-1]['crossed_m3']) < 1e-8,
                  'discharge does not account for transferred volume')
    peak = max(rows, key=lambda row: row['Q_m3_s'])
    wet = max(row['wet_m2'] for row in rows)
    check((peak['Q_m3_s'] == 0 and wet == 0) if case == 'closed' else
          peak['Q_m3_s'] > 0 and wet > 0 and rows[-1]['crossed_m3'] > 0, 'scenario response')
    check((max(row['C_m'] for row in rows) >= .02) == (case == 'breach'), 'bypass response')
    result = dict(case=case, dx_m=dx, cells=int(128*64/dx**2), steps=int(rows[-1]['steps']),
                  Qpeak_m3_s=peak['Q_m3_s'], Qpeak_s=peak['t_s'] if wet else -1,
                  wet_max_m2=wet, max_reservoir_error_m3=max(r['reservoir_error_m3'] for r in rows))
    for column in ('Q_m3_s', 'wet_m2', 'B_m', 'C_m'):
        result['mae_'+column] = sum(abs(a[column]-b[column]) for a, b in zip(rows[1:], ref[1:]))/600
    return result


def timing(case, dx, rows, samples):
    for times in samples:
        for i, row in enumerate(times, 1):
            check(row['tick'] == i and row['elapsed_ns'] > 0 and
                  row['steps'] == rows[i]['steps']-rows[i-1]['steps'], 'invalid timing record')
    totals = [sum(t['elapsed_ns'] for t in run)/1e9 for run in samples]
    durations = sorted(t['elapsed_ns']/1e6 for run in samples for t in run)
    return dict(case=case, dx_m=dx, run1_s=totals[0], run2_s=totals[1], run3_s=totals[2],
                median_s=median(totals), sim_per_real=60/median(totals),
                median_ms=median(durations), p95_ms=durations[math.ceil(.95*len(durations))-1],
                p99_ms=durations[math.ceil(.99*len(durations))-1], worst_ms=durations[-1])


def write(path, records):
    with path.open('w', newline='', encoding='utf-8') as file:
        writer = csv.DictWriter(file, fieldnames=records[0].keys(), lineterminator='\n')
        writer.writeheader()
        for row in records:
            writer.writerow({k: format(v, '.10g') if isinstance(v, float) else v for k, v in row.items()})


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('runs', type=Path, nargs=3)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    check(len({d.resolve() for d in args.runs}) == 3, 'use three independent runs')
    first = args.runs[0]
    for name in ('series.csv', 'ValleyRuns.csv'):
        original = (first/name).read_bytes()
        for folder in args.runs[1:]:
            check((folder/name).read_bytes() == original, f'{name} differs between runs')
    series = groups(first/'series.csv', 601)
    times = [groups(d/'times.csv', 600) for d in args.runs]
    metrics, outcomes, performance = [], [], []
    for (case, dx), rows in series.items():
        ref = series[case, min(GRIDS)]
        metrics.append(physics(case, dx, rows, ref))
        outcomes.extend(routes(case, dx, rows, ref))
        performance.append(timing(case, dx, rows, [run[case, dx] for run in times]))
    args.out.mkdir(parents=True, exist_ok=True)
    (args.out/'ValleyRuns.csv').write_bytes((first/'ValleyRuns.csv').read_bytes())
    write(args.out/'ValleyGrids.csv', metrics)
    write(args.out/'ValleyRoutes.csv', outcomes)
    write(args.out/'ValleyTimings.csv', performance)
    print('Verified 3 runs, 9 scenarios each, 601 samples per scenario and 4 route decisions per sample.')


if __name__ == '__main__':
    main()
