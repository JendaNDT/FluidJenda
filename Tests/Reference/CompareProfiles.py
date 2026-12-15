"""Audit signed discharges, storage and recession across the downstream valley."""
import argparse
from collections import namedtuple
import math
from pathlib import Path

from CompareGrids import check, write
from CompareRefinement import ROOT, read, verify
from CompareWave import TICKS, TOL, clock, gauge, source

XS = range(36, 128)
MODES = ('matched', 'fine')
# Include the two crossing times at the bypass. The rate window extends
# half a second on each side, even at observations near the wave front.
FRAMES = (150, 200, 250, 300, 400, 500, 540, 580, 600, 611, 624, 650, 700)
Sample = namedtuple('Sample', 'in_m3 out_m3 stored_m3 area_m2 lower_m axis_m upper_m')


def axis(x):
    # Nearest 25 cm patch centre to the analytic river axis at the profile.
    return (math.floor((32+7*math.sin((x+.125-36)*.084))*4)+.5)/4


def scan(rows, wave, mode, xs=XS):
    """Match each metre to its neighbours and to independent volume gauges."""
    result = {x: [] for x in xs}
    maximum = 0.
    for t, state in enumerate(wave):
        check(int(state['tick']) == t, 'wave sequence')
        incoming, total = float(state['in_m3']), 0.
        for x in xs:
            row = next(rows, None)
            key = f'{mode} tick {t} x {x}'
            check(row is not None and int(row['tick']) == t and int(row['x_m']) == x
                  and float(row['axis_y_m']) == axis(x), f'missing or misplaced profile {key}')
            r = Sample(*(float(row[k]) for k in Sample._fields))
            check(all(map(math.isfinite, r)) and min(r[2:]) >= 0
                  and .25*sum(r[4:]) <= r.area_m2+TOL and .25*r.area_m2 <= r.stored_m3+TOL,
                  f'invalid depth or area {key}')
            check(abs(incoming-r.in_m3) < TOL, f'discontinuous flux {key}')
            error = abs(r.in_m3-r.out_m3-r.stored_m3)
            check(error < TOL, f'unbalanced reach {key}')
            maximum = max(maximum, error)
            if x == 101:
                check(abs(r.lower_m-float(state['depth_m'])) < TOL, f'bypass gauge {key}')
            incoming = r.out_m3
            total += r.stored_m3
            result[x].append(r)
        check(abs(incoming-float(state['lost_m3'])) < TOL
              and abs(total-float(state['stored_m3'])) < TOL, f'valley balance {mode} tick {t}')
    check(next(rows, None) is None, 'extra profile')
    return result, maximum


def below(values, level):
    """First sample after the last exceedance. Blank for dry or censored series."""
    last = next((i for i in reversed(range(len(values))) if values[i] >= level), None)
    if last is None or last+1 == len(values):
        return ''
    return (last+1)/10


def snapshot(series, t):
    left, r, right = series[t-5], series[t], series[t+5]
    # The window is exactly one second. A positive fall denotes recession.
    return dict(in_m3_s=right.in_m3-left.in_m3, out_m3_s=right.out_m3-left.out_m3,
                stored_m3=r.stored_m3, area_m2=r.area_m2, lower_m=r.lower_m,
                axis_m=r.axis_m, upper_m=r.upper_m, fall_m_s=left.lower_m-right.lower_m)


def approach(profiles, tick):
    """Trace the positive depth difference backwards from the bypass.

    Only join successive metre patches where the positive difference
    increases towards the vehicle. Keep the inlet patch separate when
    locating the strongest interior difference.
    """
    coarse, fine = (profiles[m] for m in MODES)
    delta = {x: fine[x][tick].lower_m-coarse[x][tick].lower_m for x in range(36, 102)}
    peak = max(range(37, 102), key=lambda x: abs(delta[x]))
    start = 101
    while start > 37 and 0 < delta[start-1] < delta[start]:
        start -= 1
    a, b = coarse[101][tick], fine[101][tick]
    return dict(tick=tick, inlet_gap_m=delta[36], interior_peak_x_m=peak,
                interior_gap_m=delta[peak], increasing_from_x_m=start if delta[101] > 0 else '',
                bypass_gap_m=delta[101], axis_gap_m=b.axis_m-a.axis_m,
                opposite_gap_m=b.upper_m-a.upper_m, bypass_volume_gap_m3=b.stored_m3-a.stored_m3,
                inlet_volume_gap_m3=fine[36][tick].stored_m3-coarse[36][tick].stored_m3)


def compare(profiles):
    recession, frames = [], []
    for x in XS:
        # Use the same physical threshold for both meshes. Area is integrated
        # across the full width, independent of the three local probes.
        peak = max(r.area_m2 for r in profiles['matched'][x])
        for mode in MODES:
            series = profiles[mode][x]
            lower = [r.lower_m for r in series]
            area = [r.area_m2 for r in series]
            recession.append(dict(x_m=x, mode=mode, axis_y_m=axis(x),
                                  lower80_s=below(lower, .80), lower85_s=below(lower, .85),
                                  lower90_s=below(lower, .90),
                                  axis85_s=below([r.axis_m for r in series], .85),
                                  upper85_s=below([r.upper_m for r in series], .85),
                                  reference_peak_m2=peak, area65_s=below(area, .65*peak),
                                  area70_s=below(area, .70*peak), area75_s=below(area, .75*peak)))
            for t in FRAMES:
                frames.append(dict(x_m=x, mode=mode, tick=t, **snapshot(series, t)))
    return dict(ProfileRecession=recession, ProfileSnapshots=frames,
                ProfileWindow=[approach(profiles, t) for t in range(540, 651)])


def analyze(folder):
    budget = source(read(folder/'steps.csv'), read(folder/'faces.csv'))
    expected = list(read(ROOT/'WaveGauge.csv'))
    profiles, clocks = {}, {}
    for mode in MODES:
        path = folder/mode
        clocks[mode] = clock(read(path/'clock.csv'), budget)
        depths, _ = gauge(folder, mode, budget, clocks[mode])
        check(len(expected) == TICKS and all(abs(v-float(row[mode+'_m'])) < TOL
              for v, row in zip(depths, expected)), f'old gauge changed {mode}')
        profiles[mode], error = scan(read(path/'profiles.csv'), read(path/'wave.csv'), mode)
        print(f'{mode}: {len(XS)*TICKS} profiles, maximum local volume error {error:.4g} m³')
    check(clocks['matched'] == clocks['fine'], 'different clocks')
    return compare(profiles)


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
