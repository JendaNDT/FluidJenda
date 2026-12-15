"""Audit synchronized, uninterrupted bypass runs against the original breach drives."""
import argparse
import csv
from pathlib import Path

from CompareGrids import check, write
from CompareRefinement import ROOT, intervals, read, verify

GRIDS = (250, 125)  # mm
WHEELS = ('fl', 'fr', 'rl', 'rr')
METHODS = ('cell', 'linear', 'area')
DEPARTURES = range(540, 601)
STEPS = 4800  # one step per centimetre at 4 m/s, including both endpoints
STRIDES = (1, 2, 4)
LIMIT = .2


def native_peaks(folder, grid):
    actual = {}
    for r in read(folder/f'controls-{grid}.csv'):
        tick, peak, stopped = int(r['start_tick']), float(r['peak_m']), int(r['stopped'])
        check(tick in DEPARTURES and tick not in actual and float(r['dx_m']) == grid/1000
              and tick/10-1e-8 <= float(r['peak_s']) <= tick/10+12+1e-8
              and int(r['wheel']) in range(4), f'invalid control {grid} {tick}')
        check(0 <= peak < 100 and stopped == (peak >= LIMIT), f'bad control peak {grid} {tick}')
        actual[tick] = peak
    check(len(actual) == len(DEPARTURES), f'missing controls {grid}')
    return actual


def controls(folder, grid):
    old = {int(r['start_tick']): float(r[f'C_peak_{grid}_m'])
           for r in read(ROOT/'RefinementTrace.csv')
           if r['case'] == 'breach' and r['limit_cm'] == '20'}
    peaks = native_peaks(folder, grid)
    for tick, h in peaks.items():
        check((h >= LIMIT) == (old[tick] >= LIMIT) and abs(h-old[tick]) < 1e-7,
              f'original drive changed {grid} {tick}')
    return {t: int(h >= LIMIT) for t, h in peaks.items()}


def tracks(path, grid, area_only=False):
    # Process one journey at a time. Never use a stopped car as the reference
    # for the rest of the trajectory.
    with path.open(newline='', encoding='utf-8') as file:
        rows = csv.reader(file)
        names = ([f'{w}_m' for w in WHEELS] if area_only else
                 [f'{w}_{m}_m' for w in WHEELS for m in METHODS])
        check(next(rows, None) == ['start_tick', 'elapsed_step']+names, 'unexpected wheel channels')
        for tick in DEPARTURES:
            points = []
            for step in range(STEPS+1):
                row = next(rows, None)
                if not row or len(row) != len(names)+2 or int(row[0]) != tick or int(row[1]) != step:
                    raise ValueError(f'missing or misplaced sample {grid} {tick} {step}')
                h = tuple(map(float, row[2:]))
                if not all(0 <= v < 100 for v in h):
                    raise ValueError(f'bad depth {grid} {tick} {step}')
                if not area_only and grid == 250 and h[::3] != h[2::3]:
                    raise ValueError(f'25 cm area must match the cell {tick} {step}')
                points.append(h)
            yield points
        check(next(rows, None) is None, f'extra samples {grid}')


def peak(points, method):
    """For ties use the first time, then the first wheel, as in Drive::Observe."""
    return channel_peak([p[method::3] for p in points])


def channel_peak(channels):
    maxima = list(map(max, channels))
    step = maxima.index(max(maxima))
    first = next((i for i, h in enumerate(maxima) if h >= LIMIT), -1)
    result = dict(peak_m=maxima[step], peak_step=step, wheel=channels[step].index(maxima[step]),
                  hit_step=first)
    for wheel, series in zip(WHEELS, zip(*channels)):
        result[wheel+'_m'] = max(series)
        result[wheel+'_step'] = series.index(max(series))
    return result, [int(max(maxima[::s]) >= LIMIT) for s in STRIDES]


def summary(method, stride, decisions, original):
    def passes(grid):
        return [t for t in DEPARTURES if not decisions[t][grid]]

    def changed(grid):
        return sum(decisions[t][grid] != original[grid][t] for t in DEPARTURES)

    different = [t for t in DEPARTURES if decisions[t][250] != decisions[t][125]]
    return dict(method=method, sample_ms=2.5*stride, departures=len(DEPARTURES),
                pass_250_s=intervals(passes(250)), pass_125_s=intervals(passes(125)),
                differences=len(different), different_s=intervals(different),
                changed_vs_live_250=changed(250), changed_vs_live_125=changed(125))


def analyze(folder):
    original = {g: controls(folder, g) for g in GRIDS}
    streams = {g: tracks(folder/f'wheels-{g}.csv', g) for g in GRIDS}
    decisions = {(m, s): {} for m in METHODS for s in STRIDES}
    peaks = []
    for tick in DEPARTURES:
        data = {g: next(streams[g]) for g in GRIDS}
        # Use the same instant for both grids and all sampling methods. Choosing
        # each grid's own peak here would compare different positions.
        rows = {}
        for grid, points in data.items():
            for i, method in enumerate(METHODS):
                result, flags = peak(points, i)
                rows[grid, method] = dict(start_tick=tick, grid_mm=grid, method=method, **result)
                for stride, flag in zip(STRIDES, flags):
                    decisions[method, stride].setdefault(tick, {})[grid] = flag
        anchor = rows[125, 'cell']['peak_step']
        for (grid, method), row in rows.items():
            row['matched_step'] = anchor
            for w, value in zip(WHEELS, data[grid][anchor][METHODS.index(method)::3]):
                row['matched_'+w+'_m'] = value
            peaks.append(row)
    for stream in streams.values():
        check(next(stream, None) is None, 'incomplete read')
    report = [summary(m, s, choices, original) for (m, s), choices in decisions.items()]
    return dict(BypassPeaks=peaks, BypassSummary=report)


def main():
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
    print('Verified 122 controls and 585,722 synchronized frames with four wheels and three samplers.')


if __name__ == '__main__':
    main()
