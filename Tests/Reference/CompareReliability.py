"""Audit full-valley journeys and group consecutive departures by grid outcome."""
import argparse
import csv
from itertools import groupby
import math
from pathlib import Path

from CompareGrids import CASES, GRIDS, check, write

ROOT = Path(__file__).parent
N = 601
LIMITS = (20, 30)
ROADS = ('B', 'C')
SIZES = (100, 50, 25)


def read(path):
    with path.open(encoding='utf-8', newline='') as source:
        yield from csv.DictReader(source)


def check_drive(row, key):
    case, limit, t, _, _ = key
    stopped = int(row['stopped'])
    check(stopped in (0, 1) and stopped == int(row['forecast_stopped']), f'prediction {key}')
    end, y, depth, peak = (float(row[k]) for k in ('end_s', 'end_y_m', 'peak_m', 'peak_s'))
    check(all(map(math.isfinite, (end, y, depth, peak))) and int(row['wheel']) in range(4),
          f'invalid sample {key}')
    start = t*.1
    check(start <= peak <= end <= start+12+1e-8 and 8 <= y <= 56 and
          abs(y-8-4*(end-start)) < 1e-7, f'time or position {key}')
    check(depth >= 0 and stopped == (depth >= limit/100) and
          (end == peak if stopped else y == 56), f'stopping rule {key}')
    check(case != 'closed' or depth == 0, f'wet control {key}')
    return stopped, end


def audit(path):
    # The ordinary route indicator is a separate measurement, including its
    # reopening delay. Verify it without using it to decide the drive.
    transitions = {}
    for row in read(ROOT/'ValleyRoutes.csv'):
        key = row['case'], float(row['dx_m']), row['route']
        transitions[key] = [round(10*float(s)) for s in row['transitions_s'].split('|') if s]
    trips = {}
    for row in read(path):
        case, dx, t = row['case'], float(row['dx_m']), int(row['start_tick'])
        road, limit = row['route'], int(row['limit_cm'])
        key = case, limit, t, dx, road
        check(case in CASES and dx in GRIDS and t in range(N) and road in ROADS and
              limit in LIMITS and key not in trips, f'unexpected or duplicate journey {key}')
        events = transitions[case, dx, road+str(limit)]
        check(int(row['closed']) == sum(e <= t for e in events) % 2, f'route at departure {key}')
        trips[key] = check_drive(row, key)
    count = len(CASES)*len(GRIDS)*len(LIMITS)*len(ROADS)*N
    check(len(trips) == count, f'expected {count} journeys, received {len(trips)}')
    for (case, limit, t, dx, road), (stop, end) in trips.items():
        if limit == 30:
            low, before = trips[case, 20, t, dx, road]
            check(low >= stop and before <= end, f'profile order {case} {t} {dx} {road}')
    return trips


def choice(pair):
    return 'B' if not pair[0] else 'C' if not pair[1] else 'wait'


def summarize(trips, case, limit):
    pairs = [tuple(tuple(trips[case, limit, t, dx, road][0] for road in ROADS)
                   for dx in GRIDS) for t in range(N)]
    # Split on *any* outcome change, including the non-preferred route.
    windows = []
    first = 0
    for pattern, group in groupby(pairs):
        last = first + sum(1 for _ in group) - 1
        record = dict(case=case, limit_cm=limit, first_tick=first, last_tick=last)
        for size, (b, c) in zip(SIZES, pattern):
            record[f'B_stop_{size}'] = b
            record[f'C_stop_{size}'] = c
        windows.append(record)
        first = last+1
    summary = []
    for name, select in [('B', lambda pair: pair[0]), ('C', lambda pair: pair[1]), ('choice', choice)]:
        outcomes = [tuple(map(select, pattern)) for pattern in pairs]
        differences = [t for t, values in enumerate(outcomes) if len(set(values)) > 1]
        spans = []
        for _, seq in groupby(enumerate(differences), lambda it: it[1]-it[0]):
            ticks = [tick for _, tick in seq]
            spans.append(f'{ticks[0]/10:.1f}-{ticks[-1]/10:.1f}')
        summary.append(dict(case=case, limit_cm=limit, comparison=name, departures=N,
                            disagree=len(differences), intervals_s='|'.join(spans),
                            diff_100_50=sum(a != b for a, b, _ in outcomes),
                            diff_50_25=sum(b != c for _, b, c in outcomes),
                            diff_100_25=sum(a != c for a, _, c in outcomes)))
    return windows, summary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('journeys', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    parser.add_argument('--check', action='store_true', help='also compare to the published study')
    args = parser.parse_args()
    trips = audit(args.journeys)
    windows, summary = [], []
    for case in CASES:
        for limit in LIMITS:
            periods, totals = summarize(trips, case, limit)
            windows.extend(periods)
            summary.extend(totals)
    args.out.mkdir(exist_ok=True, parents=True)
    for name, rows in [('ReliabilityWindows.csv', windows), ('ReliabilitySummary.csv', summary)]:
        write(args.out/name, rows)
        if args.check:
            check(list(read(args.out/name)) == list(read(ROOT/name)), f'changed reference {name}')
    print(f'Verified {len(trips)} journeys. {len(windows)} consecutive ranges across all cases.')


if __name__ == '__main__':
    main()
