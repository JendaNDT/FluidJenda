"""Reproduce the partially loaded vessel tests, or audit their snapshots."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
build = repo/'build/load'
runs = build/'series'
archive = repo/'docs/protokoly/napln'
# dry g, initial ml, release angle, guide height mm, time step Hz, pitch mm
cases = {
    'empty': (750, 0, 12, 180, 480, 15),
    'light': (750, 216, 12, 180, 480, 15),
    'half': (750, 432, 12, 180, 480, 15),
    'medium': (750, 648, 12, 180, 480, 15),
    'full': (750, 864, 12, 180, 480, 15),
    'solid': (1182, 0, 12, 180, 480, 15),
    'level': (750, 432, 0, 180, 480, 15),
    'reverse': (750, 432, -12, 180, 480, 15),
    'fine': (750, 432, 12, 180, 960, 15),
    'dense': (750, 432, 12, 180, 480, 10),
    'raised': (750, 864, 12, 210, 480, 15),
    'tilt': (750, 864, 45, 210, 480, 15),
    'mix': (750, 864, 55, 210, 480, 15),
    'heavy': (1600, 0, 12, 180, 480, 15),
    'heavy10': (1600, 0, 12, 180, 480, 10),
    'border': (1600, 216, 12, 180, 480, 15),
    'cargo': (1600, 432, 12, 180, 480, 15),
    'cargo960': (1600, 432, 12, 180, 960, 15),
    'threshold': (1600, 432, 12, 180, 480, 10),
    'flood': (1600, 864, 12, 180, 480, 15),
    'flood10': (1600, 864, 12, 180, 480, 10),
}


def measure():
    runs.mkdir(exist_ok=True, parents=True)
    name = 'LoadRuns.exe' if sys.platform == 'win32' else 'LoadRuns'
    exe = next(p/name for p in (repo/'build/core/Release', repo/'build/core') if (p/name).is_file())
    for tag, (grams, ml, angle, height, hz, mm) in cases.items():
        layers = round(ml/(14.4*mm))
        assert abs(ml-layers*14.4*mm) < 1.e-6
        subprocess.run([exe, runs/(tag+'.csv'), *map(str, [grams, layers, angle, height, hz, mm])], check=True)


def check(folder):
    if not __debug__:
        raise RuntimeError('Checks require Python assertions')
    data = {}
    report = io.StringIO()
    writer = csv.writer(report, lineterminator='\n')
    writer.writerow(['run', 'dry_g', 'initial_ml', 'initial_deg', 'height_mm', 'hz', 'mm',
                     'final_inside_ml', 'retained_ml', 'above_ml', 'away_ml', 'from_tank_ml',
                     'mean_base_mm', 'mean_angle_deg', 'max_abs_com_x_mm', 'mean_net_force_N',
                     'final_continuous_submersion_s', 'min_clearance_last_half_s_mm',
                     'mean_support_N', 'peak_support_N'])
    for tag, spec in cases.items():
        grams, ml, angle, height, hz, mm = spec
        with (folder/(tag+'.csv')).open() as f:
            rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
        data[tag] = rows
        assert len(rows) == 121, tag
        first, last = rows[0], rows[-1]
        assert (first['centre_mm'], first['angle_deg'], first['inside_ml']) == (height, angle, ml)
        start = None
        for i, v in enumerate(rows):
            assert all(map(math.isfinite, v.values())) and abs(v['time_s']-i/60) < 1.e-9, (tag, i)
            assert v['total_ml'] == 11664+ml
            parts = [v[k] for k in ('retained_ml', 'above_ml', 'away_ml')]
            assert sum(parts) == ml and min(parts) >= 0
            assert 0 <= v['entered_ml'] <= 11664 and v['inside_ml'] == parts[0]+v['entered_ml']
            assert v['inside_ml'] == ml+(v['entries']-v['exits'])*mm**3/1000
            assert v['carried_g'] == grams+v['inside_ml']
            bottom = v['base_mm']-75*abs(math.sin(math.radians(v['angle_deg'])))
            assert bottom >= mm-1.e-6 and v['support_N'] >= 0
            assert v['base_mm'] > 0 and v['low_rim_mm'] <= v['high_rim_mm']
            for axis, ref in [('x_mm', 0), ('z_mm', v['centre_mm'])]:
                centre = (grams*ref+v['inside_ml']*v['water_'+axis])/v['carried_g']
                assert abs(centre-v['combined_'+axis]) < 1.e-7
            if i:
                prev = rows[i-1]
                for k in ('entries', 'exits'):
                    assert prev[k] <= v[k]
                dv = v['velocity_m_s']-prev['velocity_m_s']
                assert abs(grams*.001*(dv*60+9.81)-v['force_N']-v['support_N']) < 1.e-6
            if v['high_rim_mm'] < min(v['left_mm'], v['right_mm']):
                if start is None:
                    start = i
            else:
                start = None
        duration = (120-start)/60 if start is not None else 0
        clearance = min(v['high_rim_mm']-min(v['left_mm'], v['right_mm']) for v in rows[-30:])
        def mean(key):
            return round(sum(v[key] for v in rows[-30:])/30, 4)
        assert abs(mean('force_N')+mean('support_N')-grams*.00981) < .1, tag
        if tag in ('empty', 'light', 'half', 'full', 'medium', 'dense', 'fine'):
            assert all(r['inside_ml'] == ml for r in rows), tag
            ideal = 120+(grams+ml)*.001*(1/.0972-1/.0225)
            assert abs(mean('base_mm')-ideal) < 4, tag
        if tag == 'flood':
            assert duration >= .5 and last['entered_ml'] > 0
        if tag == 'tilt':
            assert last['away_ml'] > 0
        writer.writerow([tag, *spec, *[last[k] for k in ('inside_ml', 'retained_ml', 'above_ml',
                         'away_ml', 'entered_ml')], mean('base_mm'), mean('angle_deg'),
                         round(max(abs(v['combined_x_mm']) for v in rows), 4), mean('force_N'),
                         round(duration, 4), round(clearance, 4), mean('support_N'),
                         round(max(v['support_N'] for v in rows), 4)])
    assert data['empty'][-1]['base_mm'] > data['half'][-1]['base_mm'] > data['full'][-1]['base_mm']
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
