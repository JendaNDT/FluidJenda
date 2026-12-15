"""Audit each side of the x=40 m interface and the complete 72 s run."""
import argparse
import math
from pathlib import Path

from CompareGhost import SITES, XS
from CompareGrids import check, write
from CompareProfiles import below, scan
from CompareRefinement import ROOT, read, verify
from CompareShift import extra_steps, journeys, validate_control
from CompareWave import TICKS, TOL, clock

FULL = ('control', 'mixed')
CUT = ('cut-control', 'replay')
PAIRS = (FULL, CUT, ('cut-control', 'ghost'), ('ghost', 'replay'),
         ('control', 'cut-control'), ('mixed', 'replay'))


def ledger(rows, times, dam):
    """Sum accepted subface transfers. Opposite directions may coexist."""
    totals = [0.]*5
    simultaneous = 0
    history = [(0., 0., 0.)]
    for i, t in enumerate(times[1:], 1):
        r = next(rows, None)
        check(r is not None and int(r['step']) == i and float(r['end_s']) == t and
              float(r['dt_s']) > 0 and abs(t-times[i-1]-float(r['dt_s'])) < 1e-12,
              f'bad step {i}')
        values = [float(r[k]) for k in ('forward_m3', 'reverse_m3', 'west_x_m4_s',
                                       'east_x_m4_s', 'y_m4_s')]
        crossed = float(r['dam_m3'])
        check(min(values[:2]) >= 0 and all(map(math.isfinite, values)) and
              math.isfinite(crossed), f'bad transfer {i}')
        if t in dam:
            check(abs(crossed-dam[t]) < TOL, f'breach input changed {i}')
        simultaneous += int(min(values[:2]) > 0)
        totals = [v+increment for v, increment in zip(totals, values)]
        history.append((totals[0]-totals[1], totals[1], crossed))
    check(next(rows, None) is None and dam.keys() <= set(times), 'incomplete schedule')
    return history, dict(forward_m3=totals[0], reverse_m3=totals[1],
                         west_x_m4_s=totals[2], east_x_m4_s=totals[3], y_m4_s=totals[4],
                         simultaneous_steps=simultaneous)


def balance(full, initial, dam, up, net, down, lost):
    """The dam is internal only if the reservoir is part of the domain."""
    supply = initial if full else dam
    check((initial > 0 if full else initial == 0) and min(up, down, lost) >= 0 and
          -TOL <= dam <= supply+TOL and dam-net >= -TOL, 'invalid storage or source')
    errors = (up+net-supply, down+lost-net, up+down+lost-supply)
    check(all(abs(v) < TOL for v in errors), 'inconsistent interface or total volume')
    return max(map(abs, errors))


def checked_gauges(path, times, history):
    """Match the two-way exchange at each recorded tenth to its accepted steps."""
    rows = list(read(path/'wave.csv'))
    check(len(rows) == TICKS, 'incomplete water gauges')
    initial = float(rows[0]['initial_m3'])
    last_loss = retries = 0
    for t, row in enumerate(rows):
        n = int(row['steps'])
        check(int(row['tick']) == t and 0 <= n < len(times) and times[n] == t*.1 and
              float(row['initial_m3']) == initial and int(row['retries']) >= retries,
              f'bad gauge time {t}')
        retries = int(row['retries'])
        net, reverse, crossed = history[n]
        check(all(abs(float(row[k])-v) < TOL for k, v in
                  [('in_m3', net), ('back_m3', reverse), ('dam_m3', crossed)]),
              f'transfer mismatch {t}')
        lost = float(row['lost_m3'])
        check(last_loss <= lost < math.inf, 'invalid outflow')
        last_loss = lost
    return rows


def audit(path, full, times, dam, xs=XS):
    history, integrals = ledger(read(path/'exchange.csv'), times, dam)
    rows = checked_gauges(path, times, history)
    initial = float(rows[0]['initial_m3'])
    worst = 0.
    for row in rows:
        n, retries = int(row['steps']), int(row['retries'])
        net, reverse, crossed = history[n]
        up, down, lost = (float(row[k]) for k in ('west_m3', 'stored_m3', 'lost_m3'))
        worst = max(worst, balance(full, initial, crossed, up, net, down, lost))
    profiles, local = scan(read(path/'profiles.csv'), iter(rows), path.name, xs)
    depths = [r.lower_m for r in profiles[101]]
    totals = dict(mode=path.name, steps=n, retries=retries, initial_m3=initial, dam_m3=crossed,
                  west_m3=up, approach_m3=crossed-net, net_m3=net, stored_m3=down, lost_m3=lost,
                  **integrals, max_balance_error_m3=worst, max_profile_error_m3=local,
                  below_s=below(depths, .85))
    return rows, profiles, totals


def analyze(root):
    paths = {m: root/'coupled'/m for m in FULL+CUT}
    paths['ghost'] = root/'ghost/fine'
    # Every tenth for the full valley, every recorded interval on the cut.
    full_ticks = [(i*.1,) for i in range(TICKS)]
    short_ticks = [(0.,)]+[(float(r['end_s']),) for r in read(root/'shift/steps.csv')]
    dam = {float(r['end_s']): float(r['net_m3']) for r in read(root/'steps.csv')}
    check(len(dam) > 0 and max(dam) == 72, 'missing breach history')
    clocks, gauges, profiles, budgets = {}, {}, {}, []
    for mode in FULL+CUT:
        full = mode in FULL
        path = paths[mode]
        times = clocks[mode] = clock(read(path/'clock.csv'), full_ticks if full else short_ticks)
        gauges[mode], profiles[mode], totals = audit(path, full, times, {} if full else dam)
        budgets.append(totals)
        print(f"{mode}: {len(times)-1} steps, maximum volume error {totals['max_balance_error_m3']:.3g} m³")
    check(clocks['control'] == clocks['mixed'] and
          budgets[0]['initial_m3'] == budgets[1]['initial_m3'], 'different full control')
    check(clocks['cut-control'] == [v[0] for v in short_ticks], 'different cut control')
    previous = root/'ghost/control'
    check((previous/'wheels.csv').read_bytes() == (paths['cut-control']/'wheels.csv').read_bytes(),
          'different 25 cm wheel samples')
    reference, _ = scan(read(previous/'profiles.csv'), read(previous/'wave.csv'), 'original', XS)
    validate_control(reference, profiles['cut-control'])
    old = paths['ghost']
    ghost_times = clock(read(old/'clock.csv'), short_ticks)
    count, longest = extra_steps(clocks['replay'], ghost_times)
    print(f'Feedback replay: {count} extra steps, longest remainder {longest:.6g} s')
    profiles['ghost'], _ = scan(read(old/'profiles.csv'), read(old/'wave.csv'), 'ghost', XS)
    check(all(len(p[101]) == TICKS for p in profiles.values()), 'incomplete depth trace')
    trace, differences = [], []
    for t in range(TICKS):
        sample = dict(tick=t)
        for mode in paths:
            if mode != 'ghost':
                for key in ('west_m3', 'in_m3', 'back_m3', 'stored_m3', 'lost_m3', 'dam_m3'):
                    sample[f'{mode}_{key}'] = float(gauges[mode][t][key])
            for x in SITES:
                sample[f'{mode}_{x}_m'] = profiles[mode][x][t].lower_m
        trace.append(sample)
    for a, b in (FULL, CUT, ('cut-control', 'ghost')):
        for x in SITES:
            delta = [v.lower_m-u.lower_m for u, v in zip(profiles[a][x], profiles[b][x])]
            window = list(map(abs, delta[540:651]))
            differences.append(dict(reference=a, mode=b, x_m=x, at_611_m=delta[611],
                                    mean_abs_m=sum(window)/len(window), max_abs_m=max(window)))
    peaks, changes = journeys(paths, PAIRS, sample_peaks=True)
    return dict(CoupledBalance=budgets, CoupledGauge=trace, CoupledWindow=differences,
                CoupledPeaks=peaks, CoupledSummary=changes)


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
