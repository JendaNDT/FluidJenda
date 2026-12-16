"""Reproduce the two-axis water tests and the matched pouring series."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
build = repo/'build/float'
archive = repo/'docs/protokoly/plovani'
runs = build/'series'
hull = .15**2
area = .36*.27
# Height of the dry centre of mass above the base, in mm.
offset = 90 - .5*(hull*.09**2-.12**2*.075**2)/(hull*.09-.12**2*.075)*1000


def cases():
    for grams, angle in [(450, 12), (750, 12), (950, 12), (750, -12), (750, 0)]:
        yield f'float-{grams}-{angle}', 'FloatRuns', [15, 480, grams, angle]
    yield 'float-750-12-half', 'FloatRuns', [15, 960, 750, 12]
    yield 'float-750-12-scaled', 'FloatRuns', [15, 960, 750, 12, 'scaled']
    for seconds in [1, 3, 6]:
        yield f'scaled-10-{seconds}', 'SpillRuns', [10, 960, 1100, 45, 'flush-scaled', 'drive', seconds, 'slice']
    for mm in [10, 5]:
        for seconds in [1, 3, 6]:
            yield f'pour-{mm}-{seconds}', 'SpillRuns', [mm, 960, 1100, 45, 'flush', 'drive', seconds, 'slice']


def measure():
    runs.mkdir(exist_ok=True, parents=True)
    for tag, tool, args in cases():
        name = tool + ('.exe' if sys.platform == 'win32' else '')
        exe = next(p/name for p in (repo/'build/core/Release', repo/'build/core') if (p/name).is_file())
        subprocess.run([exe, runs/(tag+'.csv'), *map(str, args)], check=True)


def check(folder):
    if not __debug__:
        raise RuntimeError('Checks require Python assertions')
    data = {}
    report = io.StringIO()
    writer = csv.writer(report, lineterminator='\n')
    writer.writerow(['run', 'mm', 'hz', 'end_s', 'mass_g', 'initial_deg', 'mean_force_N', 'weight_N',
                     'mean_base_mm', 'ideal_base_mm', 'mean_angle_deg', 'turn_s', 'edge_deg',
                     'inside_ml', 'transit_ml', 'basin_ml', 'ideal_ml'])
    for tag, tool, args in cases():
        with (folder/(tag+'.csv')).open() as f:
            rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
        data[tag] = rows
        wet = tool == 'FloatRuns'
        end = 3 if wet else args[6]+2
        assert len(rows) == 60*end+1, tag
        mm, hz, amount, angle = args[:4]
        for i, v in enumerate(rows):
            assert all(map(math.isfinite, v.values())) and abs(v['time_s']-i/60) < 1.e-9, (tag, i)
            if wet:
                assert v['inside_ml'] == 0 and v['total_ml'] == 11664 and v['min_bottom_mm'] > 0
                assert v['error_Ns'] < 1.e-10 and v['error_Nms'] < 1.e-10
                if i:
                    prev = rows[i-1]
                    dv = v['velocity_m_s']-prev['velocity_m_s']
                    assert abs(amount*.001*(dv*60+9.81)-v['force_N']) < 1.e-7
            else:
                u = max(0., min(1., (i/60-.4)/args[6]))
                assert abs(v['angle_deg']-angle*u*u*(3-2*u)) < 1.e-8
                parts = (v['inside_ml'], v['transit_ml'], v['basin_ml'])
                assert sum(parts) == amount and min(parts) >= 0
                assert v['inside_ml'] == amount+(v['entries']-v['exits'])*mm**3/1000
                assert v['max_balance_Nms'] < 1.e-10
                assert abs(v['limit_ml']-(1300-500*math.tan(math.radians(v['angle_deg'])))) < 1.e-6
        if wet:
            assert rows[0]['angle_deg'] == angle and rows[0]['centre_mm'] == 180
            def mean(key):
                return sum(v[key] for v in rows[-30:])/30
            weight = amount*.00981
            base = mean('centre_mm')-offset*sum(math.cos(math.radians(v['angle_deg'])) for v in rows[-30:])/30
            ideal = 120+amount*.001*(1/area-1/hull)
            assert abs(mean('force_N')-weight) < .05 and abs(mean('angle_deg')) < 2
            assert abs(base-ideal) < 3, (tag, base, ideal)
            writer.writerow([tag, mm, hz, end, amount, angle, round(mean('force_N'), 5),
                             round(weight, 5), round(base, 3), round(ideal, 3),
                             round(mean('angle_deg'), 3)]+['']*6)
        else:
            last = rows[-1]
            assert .4 < last['first_edge_s'] < last['first_basin_s'] < end
            writer.writerow([tag, mm, hz, end]+['']*7+[args[6], round(last['first_edge_deg'], 3),
                             last['inside_ml'], last['transit_ml'], last['basin_ml'], last['limit_ml']])
    base = data['float-750-12']
    for a, b in zip(base[:20], data['float-750--12']):
        assert abs(a['centre_mm']-b['centre_mm']) < 1 and abs(a['angle_deg']+b['angle_deg']) < 1
    for key, bound in [('centre_mm', 2.), ('angle_deg', 1.)]:
        def discrepancy(suffix):
            return max(abs(a[key]-b[key]) for a, b in zip(base[:31], data['float-750-12-'+suffix]))
        assert discrepancy('scaled') < min(bound, discrepancy('half'))
    for t in (1, 3, 6):
        assert abs(data[f'pour-5-{t}'][-1]['inside_ml']-800) < abs(data[f'pour-10-{t}'][-1]['inside_ml']-800)
    return data, report.getvalue()


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    flags = parser.add_mutually_exclusive_group()
    flags.add_argument('--check', action='store_true')
    flags.add_argument('--audit', action='store_true')
    options = parser.parse_args()
    if options.audit:
        data, report = check(archive)
        assert (archive/'summary.csv').read_text() == report
    else:
        if not options.check:
            measure()
        data, report = check(runs)
        (runs/'summary.csv').write_text(report)
    print(report)
