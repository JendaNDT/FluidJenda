"""Compare the full valley at 12.5 cm with fresh 25 cm and archived coarser runs."""
import argparse
from itertools import groupby
import math
from pathlib import Path
import subprocess

from CompareGrids import CASES, check, write
from CompareReliability import LIMITS, N, ROADS, ROOT, SIZES, check_drive, choice, read


def baseline():
    """Unpack the original three-mesh experiment without assuming monotone outcomes."""
    table = {(case, limit): [] for case in CASES for limit in LIMITS}
    for row in read(ROOT/'ReliabilityWindows.csv'):
        series = table[row['case'], int(row['limit_cm'])]
        first, last = int(row['first_tick']), int(row['last_tick'])
        check(first == len(series) and first <= last < N, 'invalid reference window')
        pairs = tuple(tuple(int(row[f'{r}_stop_{size}']) for r in ROADS) for size in SIZES)
        check(all(value in (0, 1) for pair in pairs for value in pair), 'invalid reference flag')
        series.extend([pairs]*(last-first+1))
    check(all(len(rows) == N for rows in table.values()), 'incomplete reference windows')
    return table


def load_sweep(folder, case, res):
    """Check all four journeys for each tick, including the final departure."""
    tag = f'{case}-{res}'
    data = {}
    for row in read(folder/(tag+'.csv')):
        t, road, limit = int(row['start_tick']), row['route'], int(row['limit_cm'])
        key = limit, t, road
        check(row['case'] == case and float(row['dx_m']) == 1/res and key not in data and
              limit in LIMITS and t in range(N) and road in ROADS, f'invalid journey {tag} {key}')
        stopped, end = check_drive(row, (case, limit, t, 1/res, road))
        closed = int(row['closed'])
        check(closed in (0, 1), f'invalid closure flag {key}')
        data[key] = (stopped, end, float(row['peak_m']), closed)
    check(len(data) == N*4, f'incomplete {tag}')
    for t in range(N):
        for road in ROADS:
            low, high = (data[limit, t, road] for limit in LIMITS)
            check(low[0] >= high[0] and low[1] <= high[1] and low[3] >= high[3],
                  f'profile order {tag} {t} {road}')
    return data


def measurements(folder, case, res):
    rows = list(read(folder/f'{case}-{res}-metrics.csv'))
    check(len(rows) == 1, 'expected one measurement per process')
    row = rows[0]
    check(row['case'] == case and float(row['dx_m']) == 1/res and
          int(row['cells']) == 128*64*res*res and float(row['sim_s']) == 72 and
          int(row['steps']) >= 720 and int(row['retries']) >= 0, 'incorrect domain or duration')
    initial, out, stored, error, seconds = (float(row[k]) for k in
        ('initial_m3', 'out_m3', 'stored_m3', 'max_error_m3', 'seconds'))
    check(0 <= error < 1e-7 and initial > 0 and min(out, stored) >= 0 and
          abs(stored+out-initial) <= error+1e-10, 'invalid water budget')
    check(0 < seconds < math.inf and (not row['peak_rss_kib'] or int(row['peak_rss_kib']) > 0),
          'invalid performance measurement')
    return row


def intervals(ticks):
    result = []
    for _, group in groupby(enumerate(ticks), lambda item: item[1]-item[0]):
        sequence = [tick for _, tick in group]
        result.append(f'{sequence[0]/10:.1f}-{sequence[-1]/10:.1f}')
    return '|'.join(result)


def compare(case, limit, kind, series):
    # Each tuple is a single departure, ordered 1 m -> 50 -> 25 -> 12.5 cm.
    old = [t for t, (_, a, b, _) in enumerate(series) if a != b]
    new = [t for t, (_, _, b, c) in enumerate(series) if b != c]
    changed = [t for t in new if series[t][1] == series[t][2]]
    same25 = sum(series[t][3] == series[t][2] for t in old)
    same50 = sum(series[t][3] == series[t][1] for t in old)
    return dict(case=case, limit_cm=limit, comparison=kind, departures=len(series),
                disputed_50_25=len(old), follows_25=same25, follows_50=same50,
                neither=len(old)-same25-same50, changed_after_agreement=len(changed),
                diff_25_12_5=len(new), diff_50_12_5=sum(a != c for _, a, _, c in series),
                diff_100_12_5=sum(a != c for a, _, _, c in series),
                any_disagreement=sum(len(set(s)) > 1 for s in series),
                intervals_25_12_5_s=intervals(new), newly_changed_s=intervals(changed))


def analyze(folder):
    old = baseline()
    report, review, trace, costs = [], [], [], []
    for case in CASES:
        medium, fine = (load_sweep(folder, case, res) for res in (4, 8))
        costs.extend(measurements(folder, case, res) for res in (4, 8))
        for limit in LIMITS:
            decisions = []
            for t, previous in enumerate(old[case, limit]):
                keys = [(limit, t, r) for r in ROADS]
                check(tuple(medium[k][0] for k in keys) == previous[2],
                      f'25 cm baseline drift {case} {limit} {t}')
                pair = tuple(fine[k][0] for k in keys)
                decisions.append(previous+(pair,))
                record = dict(case=case, limit_cm=limit, start_tick=t,
                              B_stop_125=pair[0], C_stop_125=pair[1])
                for size, data in [(250, medium), (125, fine)]:
                    for key in keys:
                        record[f'{key[2]}_peak_{size}_m'] = repr(data[key][2])
                trace.append(record)
            for i, road in enumerate(ROADS):
                report.append(compare(case, limit, road, [tuple(p[i] for p in s) for s in decisions]))
            choices = [tuple(map(choice, s)) for s in decisions]
            report.append(compare(case, limit, 'choice', choices))
            for t, (_, a, b, c) in enumerate(choices):
                if a != b:
                    review.append(dict(case=case, limit_cm=limit, departure_s=t/10,
                                       choice_50=a, choice_25=b, choice_12_5=c,
                                       previous_12_5=choices[t-1][3] if t else '',
                                       next_12_5=choices[t+1][3] if t+1 < N else ''))
    check(len(review) == 24, 'expected the original 24 disputed decisions')
    return dict(RefinementSummary=report, RefinementDisputes=review,
                RefinementTrace=trace, RefinementCosts=costs)


def verify(name, rows):
    reference = list(read(ROOT/(name+'.csv')))
    check(len(reference) == len(rows), f'incomplete {name}')
    for expected, row in zip(reference, rows):
        check(row.keys() == expected.keys(), f'unexpected fields in {name}')
        for k, v in row.items():
            if k in ('seconds', 'peak_rss_kib'):
                continue
            if k.endswith(('_m', '_m3')) and v != '' and expected[k] != '':
                ok = abs(float(v)-float(expected[k])) <= 1e-7
            else:
                ok = v == expected[k]
            check(ok, f'{name} drift in {k}: {row}')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, help='raw journeys and measurements')
    parser.add_argument('--run', type=Path, help='generate six runs with this ReliabilityRuns executable')
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--check', action='store_true', help='also check published results')
    args = parser.parse_args()
    if args.run:
        args.folder.mkdir(exist_ok=True, parents=True)
        for case in CASES:
            for res in (4, 8):
                prefix = args.folder/f'{case}-{res}'
                subprocess.run([args.run.resolve(), '--grid', case, str(res), str(prefix)+'.csv',
                                str(prefix)+'-metrics.csv'], check=True)
    reports = analyze(args.folder)
    args.out.mkdir(exist_ok=True, parents=True)
    for name, rows in reports.items():
        path = args.out/(name+'.csv')
        check(not args.check or path.resolve().parent != ROOT.resolve(), 'separate output directory required')
        write(path, rows)
        if args.check:
            verify(name, list(read(path)))
    print('Verified 7,212 new journeys at 12.5 cm, 7,212 controls at 25 cm and 24 disputed departures.')


if __name__ == '__main__':
    main()
