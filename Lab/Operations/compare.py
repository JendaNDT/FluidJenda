"""Audit two sets of v60 recordings without assuming bitwise CPU portability."""
import argparse
import csv
import json
import math
from pathlib import Path


def require(ok, message):
    if not ok:
        raise ValueError(message)


def table(folder, name):
    with (folder/(name+'.csv')).open(encoding='utf-8', newline='') as stream:
        return list(csv.DictReader(stream))


def validate(folder, rate=600):
    rows = table(folder, 'replay')
    reports = table(folder, 'resume')
    require([int(r['run']) for r in reports] == [1, 2, 3], 'missing replay')
    starts = [0] + [int(r['start_tick']) for r in reports]
    require(0 < starts[1] < starts[2] < starts[3] < rate, 'invalid checkpoints')
    for r in reports:
        require(int(r['seconds']) == 60 and int(r['last_id']) == 2 and int(r['same_bytes']) == 1,
                'incomplete replay')
        require(all(float(v) == 0 for k, v in r.items() if '_error_' in k), 'resume error')
    events = table(folder, 'events')
    expected = [(0, 1), (0, 2), (1, 1), (1, 2), (2, 2), (3, 2)]
    require([(int(e['run']), int(e['id'])) for e in events] == expected, 'duplicate or missing ID')
    require(all(float(e['mass_kg']) == .001 and float(e['pressure_Ns']) > 0 for e in events), 'impact')
    recorded = {}
    for r in rows:
        run, tick = int(r['run']), int(r['tick'])
        key = (run, tick)
        require(key not in recorded and 0 <= run <= 3, 'duplicate or invalid tick')
        require(all(math.isfinite(float(x)) for x in r.values()), 'not finite')
        require(abs(float(r['time_s'])-tick/rate) < 1e-10, 'clock')
        require(abs(float(r['volume_m3'])-.064802) < 1e-11, 'water balance')
        if run:
            require(list(r.values())[1:] == list(recorded[0, tick].values())[1:], 'changed after load')
        recorded[key] = r
    stride=rate//60
    duration=rate*60
    for run, first in enumerate(starts):
        end = (first or starts[-1])+duration
        expected_ticks = set(range((first+stride-1)//stride*stride, end+1, stride))
        expected_ticks.update(t for t in (starts[1], starts[3], starts[1]+duration, starts[3]+duration)
                              if first <= t <= end)
        require({t for j, t in recorded if j == run} == expected_ticks, 'sampling gap')
    return {t: r for (j, t), r in recorded.items() if j == 0}, events


def compare(left, right):
    a, ea = validate(left)
    b, eb = validate(right)
    common = sorted(set(a) & set(b))
    require(len(common) >= 3601, 'short baseline')
    result = {'common_ticks': len(common)}
    for k in ('gauge_m', 'wall_m', 'z_m', 'hull_m', 'speed_m_s', 'v_m_s', 'u_m_s', 'volume_m3'):
        result[k] = max(abs(float(a[t][k])-float(b[t][k])) for t in common)
    result['event_ticks'] = max(abs(int(x['tick'])-int(y['tick'])) for x, y in zip(ea, eb))
    require(result['event_ticks'] <= 1, 'time offset above one tick')
    require(max(result[k] for k in ('gauge_m', 'wall_m', 'z_m', 'hull_m')) <= .0001,
            'position discrepancy above 0.1 mm')
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('left', type=Path)
    parser.add_argument('right', type=Path)
    args = parser.parse_args()
    print(json.dumps(compare(args.left, args.right), indent=2))
