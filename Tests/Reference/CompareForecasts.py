"""Audit 12-second forecasts against independent, recorded wheel-by-wheel drives."""
import argparse
from pathlib import Path

from CompareDrives import GRIDS, LIMITS, N, WHEELS, key, load, read
from CompareGrids import check, write


def compare(path, trips, mode):
    predictions = {}
    for row in read(path):
        k = key(row)
        check(k in trips and k not in predictions, f'unknown or duplicate departure {k}')
        check(row['stopped'] in (0, 1) and row['wheel'] in range(4), f'invalid decision {k}')
        check(0 <= row['end_s']-row['start_tick']*.1 <= 12+1e-9, f'invalid horizon {k}')
        predictions[k] = row
    check(predictions.keys() == trips.keys(), 'incomplete forecast series')
    for grid in GRIDS:
        for limit in LIMITS:
            pairs = [(trips[grid, limit, t], predictions[grid, limit, t]) for t in range(N)]

            def gap(*columns):
                return max(abs(observed[c]-predicted[c]) for observed, predicted in pairs for c in columns)

            yield dict(mode=mode, grid=grid, limit_cm=limit, runs=N,
                       passed=sum(not p['stopped'] for _, p in pairs),
                       false_pass=sum(a['stopped'] > p['stopped'] for a, p in pairs),
                       false_stop=sum(a['stopped'] < p['stopped'] for a, p in pairs),
                       current_disagrees=sum(a['closed'] != a['stopped'] for a, _ in pairs),
                       different_wheel=sum(a['wheel'] != p['wheel'] for a, p in pairs),
                       max_depth_error_m=gap('peak_m', *WHEELS, *['at_'+c for c in WHEELS]),
                       max_time_error_s=gap('end_s', 'peak_s'), max_position_error_m=gap('end_y_m'))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('forecasts', type=Path, help='directory containing auto.csv and fixed.csv')
    parser.add_argument('drives', type=Path, help='directory containing auto/ and fixed/ drive logs')
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    summary = []
    for mode in ('auto', 'fixed'):
        trips = load(args.drives/mode, fixed=mode == 'fixed')
        summary.extend(compare(args.forecasts/(mode+'.csv'), trips, mode))
    args.out.mkdir(exist_ok=True, parents=True)
    write(args.out/'ForecastSummary.csv', summary)
    for result in summary:
        check(not any(result[k] for k in ('false_pass', 'false_stop', 'different_wheel')),
              f'forecast disagreement {result}')
        check(max(result[k] for k in ('max_depth_error_m', 'max_time_error_s',
                                      'max_position_error_m')) <= 1e-7, f'forecast drift {result}')
    print(f"Verified {sum(r['runs'] for r in summary)} forecasts against both recorded modes.")


if __name__ == '__main__':
    main()
