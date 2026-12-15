"""Audit the recorded breach and the three downstream replays."""
import argparse
import math
from pathlib import Path

from CompareBypass import DEPARTURES, LIMIT, STRIDES, WHEELS, channel_peak, tracks
from CompareGrids import check, write
from CompareRefinement import ROOT, intervals, read, verify

MODES = ('coarse', 'matched', 'fine')
TICKS = 721
TOL = 1e-7


def source(steps, faces, *, shifted=False):
    """Independently integrate each 25 cm patch at the original time step."""
    first, last = (0, 256) if shifted else (104, 152)
    budget = [(0., 0., 0., 0., 0.)]
    water = normal = transverse = 0.
    for i, step in enumerate(steps, 1):
        end, dt, count = float(step['end_s']), float(step['dt_s']), int(step['faces'])
        check(int(step['step']) == i and end > budget[-1][0] and dt > 0
              and abs(end-budget[-1][0]-dt) < 1e-12 and 0 <= count <= last-first, f'interval {i}')
        previous = first-1
        for _ in range(count):
            face = next(faces, None)
            check(face is not None and int(face['step']) == i and previous < int(face['row']) < last,
                  f'bad lane at interval {i}')
            previous = int(face['row'])
            water += float(face['volume_m2_s'])*.25*dt
            normal += float(face['normal_m3_s2'])*.25*dt
            transverse += float(face['tangent_m3_s2'])*.25*dt
        out = float(step['out_m3'])
        check(abs(water-float(step['net_m3'])) < TOL and math.isfinite(normal)
              and math.isfinite(transverse) and budget[-1][4] <= out <= water+TOL,
              f'bad source balance {i}')
        budget.append((end, water, normal, transverse, out))
    check(next(faces, None) is None and budget[-1][0] == 72, 'incomplete breach')
    return budget


def clock(rows, budget):
    """A solver may split a source interval, never skip or straddle one."""
    ends = [0.]
    i = 1
    for row in rows:
        t = float(row['end_s'])
        check(i < len(budget) and int(row['interval']) == i and ends[-1] < t <= budget[i][0],
              f'bad replay step {i}')
        ends.append(t)
        if t == budget[i][0]:
            i += 1
    check(i == len(budget), 'truncated clock')
    return ends


def gauge(folder, mode, budget, times, *, signed_inlet=False, reference=None):
    depths = []
    errors = [0.]*3
    for tick, row in enumerate(read(folder/mode/'wave.csv')):
        i, n = int(row['interval']), int(row['steps'])
        check(0 <= i < len(budget) and 0 <= n < len(times), f'bad step index {mode} {tick}')
        t, water, x, y, out = budget[i]
        h, stored, lost = (float(row[k]) for k in ('depth_m', 'stored_m3', 'lost_m3'))
        check(tick == int(row['tick']) and times[n] == t == tick*.1 and int(row['retries']) >= 0
              and 0 <= h < 100 and stored >= 0 and lost >= (-1e-10 if signed_inlet else 0), f'bad gauge {mode} {tick}')
        for k, expected in zip(('in_m3', 'x_m4_s', 'y_m4_s', 'source_out_m3'), (water, x, y, out)):
            check(abs(float(row[k])-expected) < TOL, f'bad {k} {mode} {tick}')
        for j, k in enumerate(('err_m3', 'err_x_m4_s', 'err_y_m4_s')):
            value = float(row[k])
            check(errors[j] <= value and math.isfinite(value), f'bad lane totals {mode} {tick}')
            if reference is None:
                check(value < TOL, f'prescribed lane changed {mode} {tick}')
            else:
                # The sum of absolute lane departures must at least cover
                # the net change versus the previously prescribed flux.
                check(abs(budget[i][j+1]-reference[i][j+1]) <= value+TOL,
                      f'unaccounted exchange {mode} {tick}')
            errors[j] = value
        check(abs(stored+lost-water) < TOL and (mode != 'coarse' or abs(lost-out) < TOL),
              f'bad balance {mode} {tick}')
        depths.append(h)
    check(len(depths) == TICKS, f'incomplete gauge {mode}')
    wet = [i for i, value in enumerate(depths) if value-.65 >= LIMIT]
    return depths, dict(mode=mode, intervals=i, steps=n, retries=int(row['retries']),
                        in_m3=water, x_m4_s=x, y_m4_s=y, stored_m3=stored, lost_m3=lost,
                        peak_m=max(depths)-.65, peak_s=depths.index(max(depths))/10,
                        over_limit_s=intervals(wet))


def decisions(a, b, label, stride):
    def passes(flags):
        return intervals(t for t in DEPARTURES if not flags[t])

    different = [t for t in DEPARTURES if a[t] != b[t]]
    return dict(comparison=label, sample_ms=2.5*stride, departures=len(DEPARTURES),
                pass_a_s=passes(a), pass_b_s=passes(b), differences=len(different),
                different_s=intervals(different))


def control(folder, path):
    """Compare every area observation with the uncropped 25 cm valley."""
    original = tracks(path, 250)
    worst = 0.
    for trip in tracks(folder/'coarse/wheels.csv', 'coarse', area_only=True):
        reference = next(original)
        worst = max(worst, max(abs(x-y) for a, b in zip(trip, reference)
                               for x, y in zip(a, b[2::3])))
    check(next(original, None) is None and worst < TOL, '25 cm full track drift')
    return worst


def analyze(folder):
    budget = source(read(folder/'steps.csv'), read(folder/'faces.csv'))
    gauges, balance, peaks, summary = {}, [], [], []
    anchors = {int(r['start_tick']): r for r in read(ROOT/'BypassPeaks.csv')
               if r['grid_mm'] == '250' and r['method'] == 'area'}
    parent = {int(r['start_tick']): r for r in read(ROOT/'ValleyBedPeaks.csv') if r['method'] == 'area'}
    check(set(anchors) == set(parent) == set(DEPARTURES), 'missing reference departures')
    choices = {s: {'parent': {t: int(r[f'parent_stop_stride_{s}']) for t, r in parent.items()}}
               for s in STRIDES}
    clocks = {}
    for mode in MODES:
        times = clocks[mode] = clock(read(folder/mode/'clock.csv'), budget)
        gauges[mode], totals = gauge(folder, mode, budget, times)
        balance.append(totals)
        for points, t in zip(tracks(folder/mode/'wheels.csv', mode, area_only=True), DEPARTURES):
            result, flags = channel_peak(points)
            row = dict(mode=mode, start_tick=t, **result, matched_step=int(anchors[t]['matched_step']))
            for w, v in zip(WHEELS, points[row['matched_step']]):
                row['matched_'+w+'_m'] = v
            if mode == 'coarse':
                for k, v in row.items():
                    if k != 'mode':
                        check(abs(float(anchors[t][k])-v) < TOL, f'control changed {t} {k}')
            for stride, flag in zip(STRIDES, flags):
                row[f'stop_stride_{stride}'] = flag
                choices[stride].setdefault(mode, {})[t] = flag
            peaks.append(row)
    check(clocks['matched'] == clocks['fine'], 'different clocks in matched pair')
    for s, flags in choices.items():
        for a, b in [('coarse', 'parent'), ('coarse', 'fine'), ('matched', 'fine'),
                     ('coarse', 'matched'), ('parent', 'fine')]:
            summary.append(decisions(flags[a], flags[b], a+'_'+b, s))
    traces = [dict(tick=t, **{m+'_m': gauges[m][t] for m in MODES}) for t in range(TICKS)]
    return dict(WavePeaks=peaks, WaveGauge=traces, WaveBalance=balance, WaveSummary=summary)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--check', action='store_true')
    parser.add_argument('--control', type=Path, help='Full valley wheels-250.csv for sample-by-sample comparison')
    args = parser.parse_args()
    check(not args.check or args.out.resolve() != ROOT.resolve(), 'separate output directory required')
    args.out.mkdir(exist_ok=True, parents=True)
    if args.control:
        print(f'Maximum 25 cm track error: {control(args.folder, args.control):.5g} m')
    for name, rows in analyze(args.folder).items():
        path = args.out/(name+'.csv')
        write(path, rows)
        if args.check:
            verify(name, list(read(path)))
    print('Verified breach fluxes, budgets, matched clocks and 183 bypass journeys.')


if __name__ == '__main__':
    main()
