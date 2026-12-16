"""Reproduce E05 gradual filling and free motion, or audit the CSV archive."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
build = repo/'build/free'
runs = build/'series'
archive = repo/'docs/protokoly/volnost'
# spacing in mm, nominal dose in ml, rate in ml/s, maximum step in reciprocal seconds
fill = {
    'low': (15, 405, 180, 480), 'edge': (15, 432, 180, 480), 'rise': (15, 540, 180, 480),
    'low10': (10, 405, 180, 480), 'limit': (10, 425, 180, 480),
    'edge10': (10, 432, 180, 480), 'precise': (10, 540, 180, 480),
    'slow': (15, 540, 90, 480), 'half': (15, 432, 180, 240), 'fine': (15, 432, 180, 960)
}
ref = {f'{name}-{dose}': (0, dose, rate, 480)
       for name, rate in [('ref', 180), ('calm', 20)]
       for dose in (405, 420, 424, 425, 426, 432, 450, 540)}
ref.update({f'check-{rate}': (0, 432, rate, 960) for rate in (20, 180)})
motion = {name: (15, 0, 0, 480) for name in ('swim', 'deck', 'dry', 'load')}
cases = {**fill, **ref, **motion}


def measure():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release', '--parallel', '2',
                    '--target', 'FillRuns', 'FillReference', 'FreeRuns'], check=True)
    for name, args in cases.items():
        exe = 'FillRuns' if name in fill else 'FillReference' if name in ref else 'FreeRuns'
        exe += '.exe' if sys.platform == 'win32' else ''
        path = next(p/exe for p in (obj/'Release', obj) if (p/exe).is_file())
        params = args if name in fill else args[1:] if name in ref else (name,)
        subprocess.run([path, runs/(name+'.csv'), *map(str, params)], check=True)


def read(folder, name):
    with (folder/(name+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]


def audit(folder):
    stream = io.StringIO()
    out = csv.writer(stream, lineterminator='\n')
    out.writerow('case,mm,target_ml,rate_ml_s,hz,duration_s,delivered_ml,inside_ml,from_bath_ml,'
                 'reserve_g,first_nonpositive_sample_s,first_entry_s,contact_s,min_z_mm,final_support_N'.split(','))
    last = {}
    count = 0
    for name, (mm, target, rate, hz) in cases.items():
        rows = read(folder, name)
        end = 120 if name in motion else 90+math.ceil(60*target/rate)
        assert len(rows) == end+1, name
        count += len(rows)
        previous = rows[0]
        for i, r in enumerate(rows):
            def near(a, b, tol=1e-6):
                assert abs(a-b) <= tol, (name, i, a, b)

            assert all(map(math.isfinite, r.values())), (name, i)
            near(r['time_s'], i/60)
            inside = r['inside_ml']
            assert inside >= 0
            if name in motion:
                mass = 2.2 if name == 'deck' else .75
                near(sum(r['q'+axis]**2 for axis in 'wxyz'), 1, 1e-9)
                near(r['particles'], {'dry': 0, 'load': 128}.get(name, 3168))
                assert r['min_z_mm'] >= (65 if name == 'deck' else 0)-1e-6
                assert r['contact_z_N'] >= -1e-8 and inside <= 3.375*r['particles']
                for axis in 'xyz':
                    if i:
                        g = -9.81 if axis == 'z' else 0
                        near((r['v'+axis]-previous['v'+axis])*60*mass,
                             g*mass+r['water_'+axis+'_N']+r['contact_'+axis+'_N'])
            else:
                d = r['delivered_ml']
                due = min(target, max(0, i/60-.5)*rate)
                assert previous['delivered_ml']-1e-7 <= d <= due+1e-7
                near(r['reserve_g'], 425-inside)
                assert r['from_bath_ml'] >= -1e-7 and r['base_mm'] >= 0
                if name in fill:
                    near(r['particles']*mm**3/1000, 9342+d)
                    near(r['pending_ml'], due-d)
                    near(inside, r['from_feed_ml']+r['from_bath_ml'])
                    assert 0 <= r['from_feed_ml'] <= d+1e-6
                    near(r['stop_N'], 0)
                    angle = math.radians(r['angle_deg'])
                    near(r['low_mm'], r['base_mm']+90*math.cos(angle)-75*abs(math.sin(angle)))
                else:
                    near(inside, d+r['from_bath_ml'])
                    near(89.1*r['level_mm'], 9342-r['from_bath_ml']+1000*r['buoyancy_N']/9.81)
                    near(r['rim_mm'], r['base_mm']+90)
                    if inside < 1080-1e-7:
                        near(d, due)
                    assert inside <= 1080+1e-7 and r['support_N'] >= 0
                    for event in ('first_entry_s', 'contact_s'):
                        if previous[event] >= 0:
                            near(previous[event], r[event])
                        elif r[event] != -1:
                            assert previous['time_s'] < r[event] <= r['time_s']+1e-8
            previous = r
        last[name] = r
        if name in fill:
            near(d, target)
        if name in ref and r['contact_s'] >= 0:
            near(r['base_mm'], 0)
            near(r['support_N'], 6.42555)
        if name in motion and name != 'swim':
            near(r['water_z_N']+r['contact_z_N'], mass*9.81)
            near(r['min_z_mm'], 65 if name == 'deck' else 0)
        if name == 'load':
            near(rows[0]['inside_ml'], 432)
            assert 0 < inside < 432
            near(r['contact_z_N'], (.75+inside/1000)*9.81, .02)
        if name == 'swim':
            assert min(row['min_z_mm'] for row in rows) > 0
        z = r.get('min_z_mm', r.get('base_mm'))
        if name in fill:
            z -= 75*abs(math.sin(math.radians(r['angle_deg'])))
        contact = r.get('contact_s', next((v['time_s'] for v in rows if v.get('contact_z_N', 0)>0), -1))
        entry = r.get('first_entry_s', next((v['time_s'] for v in rows if v.get('from_bath_ml', 0)>0), -1))
        loss = next((v['time_s'] for v in rows if v.get('reserve_g', 1) <= 1e-8), -1)
        if name in ('calm-432', 'ref-432', 'edge', 'edge10'):
            near(loss, 21.75 if name == 'calm-432' else 172/60)
        out.writerow([name, mm, target, rate, hz, r['time_s'], r.get('delivered_ml', ''), inside,
                      r.get('from_bath_ml', '' if name == 'load' else inside), r.get('reserve_g', ''), loss, entry, contact,
                      round(z, 6), r.get('support_N', r.get('contact_z_N', r.get('stop_N')))])
    for key, rate in [('ref-432', 180), ('calm-432', 20)]:
        row = last[key]
        assert 0 < row['first_entry_s'] < row['contact_s'] and row['inside_ml'] == 1080
        assert abs(row['contact_s']-last[f'check-{rate}']['contact_s']) < .01
    assert last['calm-420']['first_entry_s'] == -1
    print(len(cases), 'runs,', count, 'samples checked')
    return stream.getvalue()


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    mode = args.add_mutually_exclusive_group()
    mode.add_argument('--audit', action='store_true', help='check the committed CSV archive')
    mode.add_argument('--check', action='store_true', help='summarize existing local runs')
    options = args.parse_args()
    if not __debug__:
        args.error('assertions must be enabled')
    if options.audit:
        assert audit(archive) == (archive/'summary.csv').read_text(encoding='ascii')
    else:
        if not options.check:
            measure()
        (runs/'summary.csv').write_text(audit(runs), encoding='ascii')
