"""Paired runtime and shared physical probes for refinement 4 vs 48 m past the dam."""
import argparse
import math
from pathlib import Path

from CompareCoupled import audit, balance
from CompareGrids import check, write
from CompareRefinement import ROOT, read, verify
from CompareShift import journeys
from CompareWave import TICKS, TOL, clock

JOINS = {'mixed': 40, 'local': 84}
SECTION = max(JOINS.values())
SITES = (SECTION, SECTION+1, 90, 101)


def timings(rows, gauges, seconds=72, joins=JOINS):
    """Match every timed block to its own solver clock. Never fix a host speed."""
    order_pair = tuple(joins)
    records = []
    for end in range(1, seconds+1):
        for order, mode in enumerate(order_pair if end % 2 else reversed(order_pair), 1):
            r = next(rows, None)
            check(r is not None and int(r['end_s']) == end and int(r['order']) == order and
                  r['mode'] == mode, f'bad run order at {end} s')
            x = joins[mode]
            west, east = x*4*256, (128-x)*8*512
            steps = int(gauges[mode][end*10]['steps'])-int(gauges[mode][end*10-10]['steps'])
            elapsed = float(r['solver_s'])
            check(int(r['join_m']) == x and int(r['west_cells']) == west and
                  int(r['east_cells']) == east and int(r['steps']) == steps and steps > 0 and
                  0 < elapsed < math.inf, f'invalid measurement {mode} at {end} s')
            records.append(dict(end_s=end, order=order, mode=mode, join_m=x, west_cells=west,
                                east_cells=east, steps=steps, seconds=elapsed))
    check(next(rows, None) is None, 'unexpected timing row')
    return records


def partition(row, profiles, t, join):
    """Cut BOTH runs at x=84. Reassign storage between the two interface positions."""
    up = float(row['west_m3'])+math.fsum(profiles[x][t].stored_m3 for x in range(join, SECTION))
    down = math.fsum(profiles[x][t].stored_m3 for x in range(SECTION, 128))
    net, lost = profiles[SECTION][t].in_m3, float(row['lost_m3'])
    dam, initial = float(row['dam_m3']), float(row['initial_m3'])
    balance(True, initial, dam, up, net, down, lost)
    return dict(up_m3=up, net_m3=net, down_m3=down, lost_m3=lost, dam_m3=dam)


def analyze(root):
    paths = {m: root/'coupled'/m for m in JOINS}
    ticks = [(t*.1,) for t in range(TICKS)]
    gauges, profiles, totals = {}, {}, []
    for mode, path in paths.items():
        times = clock(read(path/'clock.csv'), ticks)
        gauges[mode], profiles[mode], summary = audit(path, True, times, {}, range(JOINS[mode], 128))
        totals.append(summary)
    check(totals[0]['initial_m3'] == totals[1]['initial_m3'], 'different reservoirs')
    timed = timings(read(root/'coupled/timing.csv'), gauges)
    for result in totals:
        elapsed = math.fsum(r['seconds'] for r in timed if r['mode'] == result['mode'])
        print(f"{result['mode']}: {result['steps']} steps in {elapsed:.3f} s, "
              f"max volume error {result['max_balance_error_m3']:.3g} m³")
    trace = []
    for t in range(TICKS):
        sample = dict(tick=t)
        for mode, join in JOINS.items():
            volumes = partition(gauges[mode][t], profiles[mode], t, join)
            for k, v in volumes.items():
                sample[f'{mode}_{k}'] = v
            for x in SITES:
                sample[f'{mode}_{x}_m'] = profiles[mode][x][t].lower_m
        trace.append(sample)
    window = []
    for x in SITES:
        delta = [r[f'local_{x}_m']-r[f'mixed_{x}_m'] for r in trace]
        peak = max(range(540, 651), key=lambda t: abs(delta[t]))
        whole = max(range(TICKS), key=lambda t: abs(delta[t]))
        window.append(dict(x_m=x, at_611_m=delta[611], mean_abs_m=math.fsum(map(abs, delta[540:651]))/111,
                           max_abs_m=abs(delta[peak]), peak_tick=peak,
                           full_peak_delta_m=delta[whole], full_peak_tick=whole))
    peaks, changes = journeys(paths, [('mixed', 'local')], sample_peaks=True)
    return dict(PlacementTiming=timed, PlacementBalance=totals, PlacementGauge=trace,
                PlacementWindow=window, PlacementPeaks=peaks, PlacementSummary=changes)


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
