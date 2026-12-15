"""Paired run with the grid interface four metres before vs after the dam."""
import argparse
import math
from pathlib import Path

from CompareCoupled import audit, balance, checked_gauges, ledger
from CompareGrids import check, write
from ComparePlacement import SITES, partition, timings
from CompareProfiles import below, scan
from CompareRefinement import ROOT, read, verify
from CompareShift import journeys
from CompareUniform import compare, differences, opening
from CompareWave import TICKS, TOL, clock

JOINS = {'mixed': 40, 'upstream': 32}


def verify_breach(rows):
    """Integrate the independently sampled dam face, separate from the wet join."""
    start = integral = 0.
    for r in rows:
        width, crest = opening(start)
        check(float(r['width_m']) == width and abs(float(r['crest_m'])-crest) < 1e-12,
              'different breach schedule')
        integral += float(r['dam_m3_s'])*float(r['dt_s'])
        check(abs(integral-float(r['dam_m3'])) < TOL, 'dam discharge mismatch')
        start = float(r['end_s'])
        yield r


def wet_balance(r, initial_east):
    """Check all three regions, including the initially wet four metres in front of the dam."""
    initial, net, dam, west, east, forebay, reach, lost = (
        float(r[k+'_m3']) for k in ('initial', 'in', 'dam', 'west', 'stored', 'forebay', 'reach', 'lost'))
    check(0 < initial_east < initial and min(west, east, forebay, reach, lost) >= 0,
          'invalid wet-cut storage')
    errors = (west+net+initial_east-initial, east+lost-net-initial_east,
              forebay+dam-net-initial_east, east-forebay-reach, west+east+lost-initial)
    check(all(abs(v) < TOL for v in errors), 'inconsistent wet interface')
    worst = max(balance(True, initial, dam, west+forebay, dam, reach, lost), *map(abs, errors))
    # Profiles and partition() start at the dam, not at the grid boundary.
    return dict(r, west_m3=west+forebay, in_m3=dam, stored_m3=reach), worst


def upstream(path, times):
    history, integrals = ledger(verify_breach(read(path/'exchange.csv')), times, {})
    raw = checked_gauges(path, times, history)
    initial_east = float(raw[0]['stored_m3'])
    mapped, worst = [], 0.
    for row in raw:
        cut, error = wet_balance(row, initial_east)
        mapped.append(cut)
        worst = max(worst, error)
    profiles, local = scan(read(path/'profiles.csv'), iter(mapped), path.name)
    totals = dict(initial_east_m3=initial_east, west_m3=float(row['west_m3']),
                  forebay_m3=float(row['forebay_m3']), reach_m3=float(row['reach_m3']),
                  net_m3=float(row['in_m3']), **integrals, max_balance_error_m3=worst,
                  max_profile_error_m3=local)
    return mapped, profiles, totals


def analyze(root, reference_gauges=None, reference_peaks=None):
    paths = {m: root/'coupled'/m for m in JOINS}
    ticks = [(t*.1,) for t in range(TICKS)]
    gauges, profiles, totals = {}, {}, {}
    for mode, path in paths.items():
        times = clock(read(path/'clock.csv'), ticks)
        if mode == 'mixed':
            rows, sections, stats = audit(path, True, times, {})
        else:
            rows, sections, stats = upstream(path, times)
        gauges[mode], profiles[mode], totals[mode] = rows, sections, stats
    check(gauges['mixed'][0]['initial_m3'] == gauges['upstream'][0]['initial_m3'], 'changed reservoir')
    timed = timings(read(root/'coupled/timing.csv'), gauges, joins=JOINS)

    # Report the same physical section and right-hand wheel patches for every grid.
    trace = []
    for t in range(TICKS):
        sample = dict(tick=t)
        for mode, join in JOINS.items():
            volumes = partition(gauges[mode][t], profiles[mode], t, max(join, 36))
            for k, v in volumes.items():
                sample[f'{mode}_{k}'] = v
            for x in SITES:
                sample[f'{mode}_{x}_m'] = profiles[mode][x][t].lower_m
        trace.append(sample)
    reference = []
    if reference_gauges is None:
        reference_gauges = read(ROOT/'UniformGauge.csv')
    if reference_peaks is None:
        reference_peaks = read(ROOT/'UniformPeaks.csv')
    for t, r in enumerate(reference_gauges):
        check(int(r['tick']) == t, 'misaligned reference time')
        for field in ('up_m3', 'dam_m3', *(f'x{x}_m' for x in SITES)):
            r[field] = float(r[field])
            check(0 <= r[field] < math.inf, 'invalid reference gauge')
        reference.append(r)
    window = differences(reference, trace, JOINS)
    budgets = []
    for mode, join in JOINS.items():
        row, stats = gauges[mode][-1], totals[mode]
        seconds = math.fsum(r['seconds'] for r in timed if r['mode'] == mode)
        gaps = [r[mode+'_dam_m3']-u['dam_m3'] for r, u in zip(trace, reference)]
        peak = max(range(TICKS), key=lambda t: abs(gaps[t]))
        budgets.append(dict(mode=mode, join_m=join, steps=int(row['steps']), retries=int(row['retries']),
                            initial_m3=float(row['initial_m3']), initial_east_m3=stats.get('initial_east_m3', 0.),
                            west_m3=stats['west_m3'], east_m3=float(row['stored_m3']), lost_m3=float(row['lost_m3']),
                            strip_m3=stats['forebay_m3'] if mode == 'upstream' else stats['approach_m3'],
                            net_m3=stats['net_m3'], forward_m3=stats['forward_m3'], reverse_m3=stats['reverse_m3'],
                            dam_m3=float(row['dam_m3']), peak_dam_delta_m3=gaps[peak], peak_tick=peak,
                            max_balance_error_m3=stats['max_balance_error_m3'],
                            max_profile_error_m3=stats['max_profile_error_m3'],
                            below_s=below([r[mode+'_101_m'] for r in trace], .85), seconds=seconds))
        print(f"{mode}: {row['steps']} steps in {seconds:.3f} s, volume error {stats['max_balance_error_m3']:.3g} m³")
    peaks, _ = journeys(paths, [], sample_peaks=True)
    summary = compare([*peaks, *reference_peaks], tuple(JOINS))
    return dict(ApproachTiming=timed, ApproachBalance=budgets, ApproachGauge=trace,
                ApproachDepth=window, ApproachPeaks=peaks, ApproachSummary=summary)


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
