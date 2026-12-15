"""Full valley: change only the downstream bed on the 12.5 cm solver grid."""
import argparse
import math
from pathlib import Path

from CompareBypass import (DEPARTURES, LIMIT, METHODS, STRIDES, WHEELS, controls,
                           native_peaks, peak, tracks)
from CompareGrids import check, write
from CompareRefinement import ROOT, intervals, read, verify

BEDS = ('parent', 'fine')
# Mean of the four elevations under the reference square at the right front
# wheel. Inherited cells all have the original coarse cell's elevation.
ELEVATION = dict(parent=-1.1321601039870604, fine=-1.1307955865505033)


def wave(folder, mode):
    rows = list(read(folder/mode/'wave.csv'))
    check(len(rows) == 721, 'incomplete wave')
    depths = []
    error = 0
    initial = float(rows[0]['initial_m3'])
    previous_steps, previous_loss, previous_retries = -1, 0, 0
    for t, row in enumerate(rows):
        steps, retries = int(row['steps']), int(row['retries'])
        stored, lost, crossed, bed, h = (float(row[k]) for k in
            ('stored_m3', 'lost_m3', 'crossed_m3', 'bed_m', 'depth_m'))
        check(int(row['tick']) == t and steps > previous_steps and retries >= previous_retries,
              f'invalid clock {mode} {t}')
        check(math.isfinite(initial) and initial == float(row['initial_m3']) and
              initial > 0 and stored >= 0 and previous_loss <= lost <= crossed <= initial
              and abs(stored+lost-initial) < 1e-7, f'water budget {mode} {t}')
        check(abs(bed-ELEVATION[mode]) < 1e-9 and 0 <= h < 100, f'bad gauge {mode} {t}')
        check(t or steps == retries == lost == crossed == h == 0, 'incorrect initial state')
        depths.append(h)
        previous_steps, previous_loss, previous_retries = steps, lost, retries
        error = max(error, abs(stored+lost-initial))
    check(max(depths) > .65, 'missing breach wave')
    return depths, dict(mode=mode, bed_m=bed, initial_m3=initial, stored_m3=stored,
                        lost_m3=lost, crossed_m3=crossed, max_error_m3=error, steps=steps,
                        retries=retries, peak_depth_m=max(depths), peak_tick=depths.index(max(depths)))


def summarize(method, outcomes):
    # Ordering: archived 25/25, new 12.5/25, repeated 12.5/12.5 (water/bed).
    changed = [t for t, (_, b, c) in outcomes.items() if b != c]
    old = [t for t, (a, _, c) in outcomes.items() if a != c]
    resolved = [t for t in old if t in changed]
    remaining = [t for t in old if t not in changed]
    new = [t for t in changed if t not in old]
    result = dict(method=method, departures=len(outcomes))
    for i, label in enumerate(('coarse', 'parent', 'fine')):
        result[label+'_pass_s'] = intervals([t for t, flags in outcomes.items() if not flags[i]])
    for label, ticks in [('original', old), ('resolved', resolved), ('remaining', remaining),
                         ('new', new), ('changed_by_bed', changed)]:
        result[label] = len(ticks)
        result[label+'_s'] = intervals(ticks)
    return result


def compare(folder):
    gauges, stats = {}, []
    for mode in BEDS:
        gauges[mode], totals = wave(folder, mode)
        stats.append(totals)
    check(stats[0]['initial_m3'] == stats[1]['initial_m3'], 'initial volumes differ')
    trace = [dict(tick=t, parent_m=p, fine_m=f)
             for t, (p, f) in enumerate(zip(gauges['parent'], gauges['fine']))]

    old = {(int(r['start_tick']), int(r['grid_mm']), r['method']): r
           for r in read(ROOT/'BypassPeaks.csv')}
    controls(folder/'fine', 125)
    native = native_peaks(folder/'parent', 125)
    streams = {m: tracks(folder/m/'wheels-125.csv', 125) for m in BEDS}
    peaks, changes = [], {m: {} for m in METHODS}
    for t in DEPARTURES:
        sample = {m: next(s) for m, s in streams.items()}
        anchor = int(old[t, 125, 'cell']['peak_step'])
        for i, method in enumerate(METHODS):
            parent, p_flags = peak(sample['parent'], i)
            fine, f_flags = peak(sample['fine'], i)
            for mode, values in [('parent', parent), ('fine', fine)]:
                values['matched_step'] = anchor
                for wheel, h in zip(WHEELS, sample[mode][anchor][i::3]):
                    values['matched_'+wheel+'_m'] = h
            for key, value in fine.items():
                expected = float(old[t, 125, method][key])
                check(abs(value-expected) < 1e-7, f'fine repeat mismatch {method} {t} {key}')
            coarse = old[t, 250, method]
            a = int(int(coarse['hit_step']) >= 0)
            changes[method][t] = (a, p_flags[0], f_flags[0])
            entry = dict(start_tick=t, method=method, **parent,
                         coarse_peak_m=coarse['peak_m'], fine_peak_m=fine['peak_m'],
                         parent_native_m=native[t])
            for stride, p, f in zip(STRIDES, p_flags, f_flags):
                entry[f'parent_stop_stride_{stride}'] = p
                entry[f'fine_stop_stride_{stride}'] = f
            peaks.append(entry)
    for s in streams.values():
        check(next(s, None) is None, 'incomplete read')
    summary = [summarize(m, table) for m, table in changes.items()]
    check(summary[METHODS.index('area')]['original'] == 17, 'baseline dispute count changed')
    return dict(ValleyBedPeaks=peaks, ValleyBedSummary=summary,
                ValleyBedGauge=trace, ValleyBedBalance=stats)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    check(not args.check or args.out.resolve() != ROOT.resolve(), 'separate output directory required')
    args.out.mkdir(exist_ok=True, parents=True)
    for name, rows in compare(args.folder).items():
        target = args.out/(name+'.csv')
        write(target, rows)
        if args.check:
            verify(name, list(read(target)))
    print('Verified both 72 s waves, 61 paired departures and all 17 original area disagreements.')


if __name__ == '__main__':
    main()
