"""Audit the state-driven west boundary at x=40 m against the prescribed flux."""
import argparse
import math
from pathlib import Path

from CompareGrids import check, write
from CompareProfiles import FRAMES, below, scan
from CompareRefinement import ROOT, read, verify
from CompareShift import CUT, extra_steps, journeys
from CompareWave import TICKS, TOL, clock, gauge, source

XS = range(CUT, 128)
SITES = (40, 41, 90, 101)
PAIRS = (('control', 'fixed'), ('control', 'clock'), ('control', 'ghost'),
         ('fixed', 'clock'), ('fixed', 'ghost'), ('clock', 'ghost'))


def outside(frames, states, budget):
    """Sparse western column. Rows omitted from a frame are initially dry."""
    i = 0
    for i, frame in enumerate(frames, 1):
        count = int(frame['rows'])
        check(i < len(budget) and int(frame['step']) == i and 0 <= count <= 256
              and float(frame['start_s']) == budget[i-1][0], f'bad exterior frame {i}')
        previous = -1
        for _ in range(count):
            r = next(states, None)
            check(r is not None and int(r['step']) == i and previous < int(r['row']) < 256,
                  f'bad exterior row {i}')
            h, qx, qy = (float(r[k]) for k in ('h_m', 'qx_m2_s', 'qy_m2_s'))
            check(0 < h < 100 and math.isfinite(qx) and math.isfinite(qy), f'bad exterior state {i}')
            previous = int(r['row'])
    check(i == len(budget)-1 and next(states, None) is None, 'incomplete exterior recording')


def integrate(rows, times, prescribed, fixed):
    """Recover water and impulses using accepted steps, not prescribed rates."""
    budget = [prescribed[0]]
    net = back = x = y = 0.
    for j in range(1, len(times)):
        r = next(rows, None)
        i = len(budget)
        check(r is not None and i < len(prescribed) and int(r['interval']) == i and
              float(r['end_s']) == times[j] <= prescribed[i][0], f'exchange time {j}')
        dt, q, reverse, normal, transverse = (float(r[k]) for k in
            ('dt_s', 'net_m3_s', 'reverse_m3_s', 'x_m4_s2', 'y_m4_s2'))
        check(dt > 0 and abs(times[j]-times[j-1]-dt) < 1e-12 and
              0 <= reverse and q+reverse >= -1e-10 and
              all(map(math.isfinite, (q, reverse, normal, transverse))), f'exchange rate {j}')
        net += dt*q
        back += dt*reverse
        x += dt*normal
        y += dt*transverse
        if times[j] == prescribed[i][0]:
            if fixed:
                check(all(abs(a-b) < TOL for a, b in zip((net, x, y), prescribed[i][1:4])),
                      f'control integral changed {i}')
            budget.append((times[j], net, x, y, prescribed[i][4]))
    check(next(rows, None) is None and len(budget) == len(prescribed), 'incomplete exchange')
    return budget, back


def summarize(series):
    """Use the same 111 timestamps in the critical window, including both ends."""
    rows = []
    for x in SITES:
        ref = series['control'][x]
        for mode in ('fixed', 'clock', 'ghost'):
            delta = [abs(series[mode][x][t].lower_m-ref[t].lower_m) for t in range(540, 651)]
            rows.append(dict(mode=mode, x_m=x, samples=len(delta),
                             mean_abs_m=sum(delta)/len(delta), max_abs_m=max(delta)))
    return rows


def analyze(folder):
    base, trial = folder/'shift', folder/'ghost'
    paths = dict(control=trial/'control', fixed=base/'fine', clock=trial/'clock', ghost=trial/'fine')
    expected = source(read(base/'steps.csv'), read(base/'faces.csv'), shifted=True)
    outside(read(trial/'frames.csv'), read(trial/'states.csv'), expected)
    for name in ('wave', 'profiles', 'clock', 'wheels'):
        file = name+'.csv'
        check((base/'control'/file).read_bytes() == (trial/'control'/file).read_bytes(),
              f'25 cm cropped control changed {file}')
    profiles, times, balances = {}, {}, []
    for mode, path in paths.items():
        ends = times[mode] = clock(read(path/'clock.csv'), expected)
        budget, back = expected, None
        if mode != 'fixed':
            budget, back = integrate(read(path/'exchange.csv'), ends, expected, mode != 'ghost')
        depths, row = gauge(path.parent, path.name, budget, ends, signed_inlet=True,
                            reference=expected if mode == 'ghost' else None)
        row.update(mode=mode, below_s=below(depths, .85))
        if back is not None:
            row.update(forward_m3=row['in_m3']+back, reverse_m3=back)
            balances.append(row)
        profiles[mode], error = scan(read(path/'profiles.csv'), read(path/'wave.csv'), mode, XS)
        print(f'{mode}: {len(ends)-1} steps, maximum reach error {error:.3g} m³')
    check(times['control'] == [s[0] for s in expected], 'unexpected control subdivision')
    for a, b in [('ghost', 'fixed'), ('clock', 'ghost')]:
        count, tail = extra_steps(times[a], times[b])
        print(f'{a} vs {b}: {count} extra steps, longest remainder {tail:.5g} s')
    snapshots, trace = [], []
    for t in FRAMES:
        for x in XS:
            row = dict(tick=t, x_m=x)
            for mode in paths:
                patch = profiles[mode][x][t]
                row[mode+'_m'] = patch.lower_m
                row[mode+'_stored_m3'] = patch.stored_m3
            snapshots.append(row)
    for t in range(TICKS):
        row = dict(tick=t)
        for mode in paths:
            row[mode+'_net_m3'] = profiles[mode][CUT][t].in_m3
            for x in SITES:
                row[f'{mode}_{x}_m'] = profiles[mode][x][t].lower_m
        trace.append(row)
    peaks, changes = journeys(paths, PAIRS, sample_peaks=True)
    return dict(GhostBalance=balances, GhostGauge=trace, GhostWindow=summarize(profiles),
                GhostProfiles=snapshots, GhostPeaks=peaks, GhostSummary=changes)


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


if __name__ == '__main__':
    main()
