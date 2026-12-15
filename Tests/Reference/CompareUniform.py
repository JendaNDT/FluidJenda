"""Audit the single-grid reference and compare it with both v17 placements."""
import argparse
import math
from pathlib import Path

from CompareBypass import DEPARTURES, LIMIT, STRIDES
from CompareCoupled import balance
from CompareGrids import check, write
from ComparePlacement import JOINS, SITES, partition
from CompareProfiles import below, scan
from CompareRefinement import ROOT, intervals, read, verify
from CompareShift import journeys
from CompareWave import TICKS, TOL

MODES = (*JOINS, 'uniform')
FIELDS = ('peak_m', 'stride_2_m', 'stride_4_m')


def opening(t):
    # The crest is still level at 3 m on the first step. Each newly
    # lowered 25 cm segment spans exactly two adjacent fine faces.
    progress = min(t/4, 1.)
    width = 0. if t == 0 else .5*sum((j+.5)*.25 <= 1+5*progress for j in range(24))
    return width, 3*(1-progress)


def check_steps(steps, ticks=TICKS):
    history = [(0, 0., 0.)]
    start = integral = lost = 0.
    for i, row in enumerate(steps, 1):
        tick = len(history)
        end, dt, q, crossed, out = (float(row[k]) for k in
                                    ('end_s', 'dt_s', 'dam_m3_s', 'dam_m3', 'lost_m3'))
        check(tick < ticks and tick == int(row['interval']) and int(row['step']) == i and
              start < end <= tick*.1 and dt > 0 and abs(end-start-dt) < 1e-12, f'bad step {i}')
        width, crest = opening(start)
        check(float(row['width_m']) == width and abs(float(row['crest_m'])-crest) < 1e-12,
              f'breach geometry {i}')
        integral += q*dt
        check(abs(integral-crossed) < TOL and lost <= out < math.inf, f'bad transfer {i}')
        start, lost = end, out
        if end == tick*.1:
            history.append((i, integral, out))
    check(len(history) == ticks, 'incomplete run')
    return history


def gauges(folder):
    history = check_steps(read(folder/'clock.csv'))
    rows = list(read(folder/'wave.csv'))
    check(len(rows) == TICKS, 'missing gauges')
    initial = float(rows[0]['initial_m3'])
    worst = attempts = seconds = 0.
    for t, row in enumerate(rows):
        steps, dam, lost = history[t]
        check(int(row['tick']) == t and int(row['steps']) == steps and
              int(row['retries']) >= attempts and float(row['initial_m3']) == initial and
              abs(float(row['in_m3'])-dam) < TOL and abs(float(row['lost_m3'])-lost) < TOL,
              f'gauges disagree with clock {t}')
        elapsed = float(row['seconds'])
        check((seconds < elapsed < math.inf if t else elapsed == 0), f'bad solver time {t}')
        seconds, attempts = elapsed, int(row['retries'])
        row['dam_m3'] = row['in_m3']
        worst = max(worst, balance(True, initial, dam, float(row['west_m3']), dam,
                                   float(row['stored_m3']), lost))
    profiles, local = scan(read(folder/'profiles.csv'), iter(rows), 'uniform')
    trace = []
    for t, row in enumerate(rows):
        # Reconstruct the same cut 48 m below the dam as in the paired run.
        sample = dict(tick=t, **partition(row, profiles, t, 36))
        for x in SITES:
            sample[f'x{x}_m'] = profiles[x][t].lower_m
        trace.append(sample)
    summary = dict(cells=1024*512, steps=steps, retries=attempts, initial_m3=initial,
                   reservoir_m3=float(row['west_m3']), dam_m3=dam, reach_m3=float(row['stored_m3']),
                   lost_m3=lost, max_balance_error_m3=worst, max_profile_error_m3=local,
                   below_s=below([r['x101_m'] for r in trace], .85), seconds=seconds)
    return trace, summary


def differences(trace, placed, candidates=JOINS):
    check(len(placed) == len(trace) == TICKS and
          all(int(r['tick']) == t for t, r in enumerate(placed)), 'misaligned placement gauges')
    result = []
    for mode in candidates:
        check(abs(float(placed[0][mode+'_up_m3'])-trace[0]['up_m3']) < 1.e-6, 'changed reservoir')
        for x in SITES:
            other = [float(r[f'{mode}_{x}_m']) for r in placed]
            check(all(0 <= v < math.inf for v in other), 'invalid gauge')
            delta = [v-r[f'x{x}_m'] for v, r in zip(other, trace)]
            whole = max(range(TICKS), key=lambda t: abs(delta[t]))
            peak = max(range(540, 651), key=lambda t: abs(delta[t]))
            result.append(dict(mode=mode, x_m=x, at_611_m=delta[611],
                               mean_abs_m=math.fsum(map(abs, delta[540:651]))/111,
                               max_abs_m=abs(delta[peak]), peak_tick=peak,
                               full_peak_delta_m=delta[whole], full_peak_tick=whole))
    return result


def compare(peaks, candidates=tuple(JOINS)):
    """Count both the split votes and the errors shared by the two placements."""
    modes = (*candidates, 'uniform')
    samples = {mode: [] for mode in modes}
    for row in peaks:
        m = row['mode']
        check(m in samples and int(row['start_tick']) == 540+len(samples[m]), 'misaligned drive')
        values = tuple(float(row[k]) for k in FIELDS)
        check(0 <= values[2] <= values[1] <= values[0] < math.inf and
              (values[0] >= LIMIT) == (int(row['hit_step']) >= 0), 'bad maximum')
        samples[m].append(values)
    check(all(len(s) == len(DEPARTURES) for s in samples.values()), 'missing drives')
    result = []
    for j, stride in enumerate(STRIDES):
        heights = {m: {t: v[j] for t, v in zip(DEPARTURES, samples[m])} for m in modes}
        passed = {m: {t for t, h in heights[m].items() if h < LIMIT} for m in modes}
        disputed = passed[candidates[0]] ^ passed[candidates[1]]
        reference = passed['uniform']
        for mode in candidates:
            diff = passed[mode] ^ reference
            errors = [abs(heights[mode][t]-heights['uniform'][t]) for t in DEPARTURES]
            result.append(dict(mode=mode, sample_ms=2.5*stride, departures=len(DEPARTURES),
                               pass_s=intervals(sorted(passed[mode])), reference_s=intervals(sorted(reference)),
                               differences=len(diff), different_s=intervals(sorted(diff)),
                               extra_passes=len(passed[mode]-reference), extra_stops=len(reference-passed[mode]),
                               disputed=len(disputed), disputed_matches=len(disputed-diff),
                               shared_differences=len(diff-disputed), shared_s=intervals(sorted(diff-disputed)),
                               mean_abs_peak_m=math.fsum(errors)/len(errors), max_abs_peak_m=max(errors)))
    return result


def analyze(folder):
    trace, total = gauges(folder)
    window = differences(trace, list(read(ROOT/'PlacementGauge.csv')))
    peaks, _ = journeys({'uniform': folder}, [], sample_peaks=True)
    summary = compare([*read(ROOT/'PlacementPeaks.csv'), *peaks])
    print(f"Uniform: {total['steps']} steps, maximum volume error {total['max_balance_error_m3']:.3g} m³")
    return dict(UniformBalance=[total], UniformGauge=trace, UniformDepth=window,
                UniformPeaks=peaks, UniformSummary=summary)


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
