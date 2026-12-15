"""Measure the effect of shifting a prescribed flux boundary from 36 to 40 m."""
import argparse
from pathlib import Path

from CompareBypass import DEPARTURES, STRIDES, channel_peak, tracks
from CompareGrids import check, write
from CompareProfiles import FRAMES, XS, below, scan
from CompareRefinement import ROOT, read, verify
from CompareWave import TOL, TICKS, clock, decisions, gauge, source

MODES = ('control', 'original', 'clock', 'shifted')
CUT = 40


def corrections(rows, steps):
    """Log the amount moved, counting each transfer only once."""
    total = outside = distance = count = prior = 0
    for row in rows:
        i, a, b = (int(row[k]) for k in ('step', 'from_row', 'to_row'))
        volume = float(row['volume_m3'])
        check(1 <= i <= steps and prior <= i and a != b and min(a, b) >= 0
              and max(a, b) < 512 and 0 < volume < 100, 'invalid return transfer')
        total += volume
        if a//2 != b//2:
            outside += volume
        distance = max(distance, abs(a-b))
        count += 1
        prior = i
    return dict(transfers=count, moved_m3=total, outside_pair_m3=outside,
                furthest_m=distance*.125)


def extra_steps(ends, required):
    """The original-domain control may subdivide a target for CFL stability."""
    check(ends[0] == required[0] == 0 and ends[-1] == required[-1] == 72, 'clock endpoints')
    extra = []
    i = 1
    for j in range(1, len(ends)):
        t = ends[j]
        check(t > ends[j-1] and t <= required[i], 'missing common time')
        if t == required[i]:
            i += 1
        else:
            extra.append(ends[j+1]-t)
    return len(extra), max(extra, default=0.)


def validate_control(reference, cropped):
    # Compare every original sample in the physical overlap, not just
    # the depth directly next to the newly imposed boundary.
    worst = 0.
    for x in range(CUT, 128):
        check(len(reference[x]) == len(cropped[x]) > 0, f'incomplete control at {x} m')
        for a, b in zip(reference[x], cropped[x]):
            worst = max(worst, *(abs(l-r) for l, r in zip(a, b)))
    check(worst < TOL, 'cropped 25 cm profiles changed')
    return worst


def journeys(paths, pairs=(('control', 'original'), ('control', 'shifted'), ('original', 'clock'),
                           ('clock', 'shifted'), ('original', 'shifted')), *, sample_peaks=False):
    results, flags = [], {s: {} for s in STRIDES}
    for mode, folder in paths.items():
        for points, t in zip(tracks(folder/'wheels.csv', mode, area_only=True), DEPARTURES):
            values, stopped = channel_peak(points)
            if sample_peaks:
                for stride in STRIDES[1:]:
                    sampled, _ = channel_peak(points[::stride])
                    values[f'stride_{stride}_m'] = sampled['peak_m']
                    values[f'stride_{stride}_step'] = sampled['peak_step']*stride
            results.append(dict(mode=mode, start_tick=t, **values))
            for s, flag in zip(STRIDES, stopped):
                flags[s].setdefault(mode, {})[t] = flag
    reports = []
    for stride, picks in flags.items():
        for a, b in pairs:
            reports.append(decisions(picks[a], picks[b], a+'_'+b, stride))
    return results, reports


def analyze(folder):
    cut = folder/'shift'
    paths = dict(control=folder/'matched', original=folder/'fine',
                 clock=cut/'clock', shifted=cut/'fine')
    original = source(read(folder/'steps.csv'), read(folder/'faces.csv'))
    boundary = source(read(cut/'steps.csv'), read(cut/'faces.csv'), shifted=True)
    shift_times = [r[0] for r in boundary]
    moved = corrections(read(cut/'fine/returns.csv'), len(boundary)-1)
    profiles, clocks, totals = {}, {}, []
    for name, path in [*paths.items(), ('cropped', cut/'control')]:
        shortened = name in ('shifted', 'cropped')
        budget = boundary if shortened else original
        ends = clocks[name] = clock(read(path/'clock.csv'), budget)
        depths, row = gauge(path.parent, path.name, budget, ends, signed_inlet=shortened)
        row['mode'] = name
        row['below_s'] = below(depths, .85)
        totals.append(row)
        profiles[name], error = scan(read(path/'profiles.csv'), read(path/'wave.csv'), name,
                                     range(CUT, 128) if shortened else XS)
        print(f'{name}: {len(ends)-1} steps, maximum reach error {error:.3g} m³')
    check(clocks['control'] == clocks['original'] == shift_times == clocks['cropped'],
          'new cut must be recorded and checked on the original common clock')
    n, longest = extra_steps(clocks['clock'], clocks['shifted'])
    print(f'Clock control: {n} additional subdivisions, largest residual {longest:.4g} s')
    worst = validate_control(profiles['control'], profiles['cropped'])
    print(f'Maximum 25 cm profile difference: {worst:.4g}')
    # The source rerun and cropped control must recover the same car
    # trajectories. This also covers samples after the first stop.
    for other in (cut/'source', cut/'control'):
        check((other/'wheels.csv').read_bytes() == (folder/'matched/wheels.csv').read_bytes(),
              '25 cm wheel control changed')
    for file in ('wave.csv', 'profiles.csv', 'clock.csv'):
        check((cut/'source'/file).read_bytes() == (folder/'matched'/file).read_bytes(),
              f'original control changed: {file}')
    samples = []
    for t in FRAMES:
        for x in XS:
            row = dict(tick=t, x_m=x)
            for name in MODES:
                r = profiles[name].get(x)
                for k in ('lower_m', 'axis_m', 'stored_m3', 'area_m2'):
                    row[name+'_'+k] = getattr(r[t], k) if r else ''
            samples.append(row)
    traces = []
    for t in range(TICKS):
        r = dict(tick=t)
        for x in (36, 40, 41, 90, 101):
            for name in MODES:
                if x in profiles[name]:
                    r[f'{name}_{x}_m'] = profiles[name][x][t].lower_m
        traces.append(r)
    peaks, results = journeys(paths)
    return dict(ShiftBalance=totals, ShiftReturns=[moved], ShiftSummary=results,
                ShiftPeaks=peaks, ShiftProfiles=samples, ShiftGauge=traces)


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
