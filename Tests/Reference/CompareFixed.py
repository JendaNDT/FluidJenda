"""Recompute all three networks at the same physical time steps, audit against the adaptive runs."""
import argparse
import math
from pathlib import Path

from CompareApproach import JOINS, analyze as paired
from CompareGrids import check, write
from CompareRefinement import ROOT, intervals, read, verify
from CompareShift import journeys
from CompareUniform import DEPARTURES, FIELDS, LIMIT, STRIDES, gauges
from CompareWave import TICKS


def schedule(rows, ticks=TICKS):
    times = []
    for i, row in enumerate(rows, 1):
        tick = (i+39)//40
        end = float(row['end_s'])
        check(tick < ticks and int(row['interval']) == tick and
              abs(end-i/400) < 1e-12 and ('dt_s' not in row or abs(float(row['dt_s'])-.0025) < 1e-12),
              f'invalid 2.5 ms step {i}')
        times.append(end)
    check(len(times) == (ticks-1)*40, 'incomplete fixed clock')
    return times


def changes(old, new):
    def group(rows):
        by = {k: [] for k in (*JOINS, 'uniform')}
        for row in rows:
            mode = row['mode']
            check(mode in by and int(row['start_tick']) == 540+len(by[mode]), 'unsorted maxima')
            values = [float(row[k]) for k in FIELDS]
            check(0 <= values[2] <= values[1] <= values[0] < math.inf, 'invalid wheel data')
            by[mode].append(values)
        check(all(len(rows) == len(DEPARTURES) for rows in by.values()), 'missing maxima')
        return by
    a, b = group(old), group(new)
    report = []
    for j, stride in enumerate(STRIDES):
        for mode in a:
            before, after = ([data[mode][i][j] for i in range(len(DEPARTURES))] for data in (a, b))
            passed, fixed = ({t for t, h in zip(DEPARTURES, series) if h < LIMIT}
                             for series in (before, after))
            delta = [y-x for x, y in zip(before, after)]
            worst = max(range(len(delta)), key=lambda i: abs(delta[i]))
            report.append(dict(mode=mode, sample_ms=2.5*stride, adaptive_s=intervals(sorted(passed)),
                               fixed_s=intervals(sorted(fixed)), changed=len(passed ^ fixed),
                               changed_s=intervals(sorted(passed ^ fixed)), worst_tick=DEPARTURES[worst],
                               worst_delta_m=delta[worst], mean_abs_m=math.fsum(map(abs, delta))/len(delta)))
    return report


def analyze(root):
    ref = root/'uniform'
    times = schedule(read(ref/'clock.csv'))
    trace, total = gauges(ref)
    peaks, _ = journeys({'uniform': ref}, [], sample_peaks=True)
    for mode in JOINS:
        check(schedule(read(root/'coupled'/mode/'clock.csv')) == times, 'different accepted times')
    results = paired(root, trace, peaks)
    check(all(int(r['retries']) == 0 for r in [total, *results['ApproachBalance']]), 'retried step')
    previous = [*read(ROOT/'ApproachPeaks.csv'), *read(ROOT/'UniformPeaks.csv')]
    delta = changes(previous, [*results['ApproachPeaks'], *peaks])
    return {**{'Fixed'+k[len('Approach'):]: v for k, v in results.items()},
            'FixedUniformBalance': [total], 'FixedUniformGauge': trace, 'FixedUniformPeaks': peaks,
            'FixedChanges': delta}


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    check(not args.check or args.out.resolve() != ROOT.resolve(), 'separate output directory required')
    args.out.mkdir(exist_ok=True, parents=True)
    for name, rows in analyze(args.folder).items():
        path = args.out/(name+'.csv')
        write(path, rows)
        if args.check:
            verify(name, list(read(path)))
