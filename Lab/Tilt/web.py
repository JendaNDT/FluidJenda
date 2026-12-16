"""Validate the CPU captures and pack them into a single offline viewer."""
import argparse
import base64
import csv
import io
import json
import math
from pathlib import Path
import struct

lab = Path(__file__).resolve().parent
repo = lab.parents[1]
output = repo / 'build/lean'
field = output / 'field'
parser = argparse.ArgumentParser()
mode = parser.add_mutually_exclusive_group()
mode.add_argument('--coarse', action='store_true')
mode.add_argument('--audit', action='store_true', help='verify the checked-in series without rendering')
args = parser.parse_args()
if args.audit:
    field = repo / 'docs/protokoly/naklon'
if not __debug__:
    raise RuntimeError('The checks require Python assertions')


def encode(path):
    data = path.read_bytes()
    offset = 0
    frames = []
    for frame in range(136):
        start = offset
        while True:
            x = struct.unpack_from('<H', data, offset)[0]
            offset += 2
            if x == 65535:
                break
            z, depth = struct.unpack_from('<HB', data, offset)
            assert x >> 13 <= 2 and x & 8191 <= 3200 and z <= 6400 and depth <= 240
            offset += 3
        assert offset > start+2
        frames.append(base64.b64encode(data[start:offset-2]).decode('ascii'))
    assert offset == len(data)
    return frames


def check(path, n, hz, tilt, mode, count=271):
    with path.open() as f:
        rows = list(csv.DictReader(f))
    assert len(rows) == count
    quantum = (1000 // n)**3 / 1000
    total = int(20480 / quantum)
    points = []
    entered = exited = 0
    retries = 0
    for i, row in enumerate(rows):
        v = {k: float(x) for k, x in row.items()}
        assert all(map(math.isfinite, v.values())) and abs(v['time_s']-i/60) < 1.e-9
        assert v['count'] == total and v['spacing_mm'] == 1000 / n
        assert v['hz'] == hz and v['pressure_wall'] == mode
        assert v['in_count'] >= entered and v['out_count'] >= exited
        entered, exited = v['in_count'], v['out_count']
        assert v['inside_ml'] == (entered-exited)*quantum
        assert v['inside_ml'] >= 0 and v['above_rim_ml'] >= 0
        assert v['inside_ml'] + v['above_rim_ml'] <= 20480
        u = min(1., max(0., (i/60-.3)/1.4))
        pitch = tilt*u**3*(10+u*(-15+6*u))
        assert abs(v['angle_deg']-pitch) < 1.e-8
        assert abs(v['centre_x_m']-(.16+.069*math.sin(math.radians(pitch)))) < 1.e-8
        retries += int(v['retries'])
        if i % 2 == 0:
            points.append([round(v['rim_m']*1000, 3), round(v['centre_x_m']*1000, 3),
                           round(v['angle_deg'], 4), int(v['inside_ml']), int(v['above_rim_ml']),
                           round(v['wall_reaction_N'], 3)])
    assert abs(v['angle_deg']-tilt) < 1.e-9 and v['rim_m'] == .38
    limit = 1300 - 500*math.tan(math.radians(tilt))
    reaction = sum(float(r['wall_reaction_N']) for r in rows[-30:])/30
    summary = [path.stem, 1000//n, hz, tilt, mode, int(v['inside_ml']), int(v['above_rim_ml']),
               round(limit, 3), round(v['inside_ml']-limit, 3), round(reaction, 5), round(-reaction*1000/9.81, 2), retries]
    return points, summary


captures = {}
summary = []
for n in ([50] if args.coarse else [50, 100]):
    for angle in [0, 15, 30, 45, None]:
        tag = f'wall-{n}-{angle}' if angle is not None else f'contact-{n}'
        path = field / (tag+'.csv')
        points, row = check(path, n, 480, angle or 0, int(angle is not None))
        summary.append(row)
        captures[tag] = dict(points=points, load=row[-2])
        if not args.audit:
            captures[tag]['frames'] = encode(path.with_suffix('.csv.bin'))
    with_pressure = captures[f'wall-{n}-0']
    contact = captures[f'contact-{n}']
    assert abs(with_pressure['points'][-1][3]-1300) < abs(contact['points'][-1][3]-1300)
    assert abs(with_pressure['load']-1300) < abs(contact['load']-1300)
summary.append(check(field / 'wall-50-240.csv', 50, 240, 0, 1)[1])
settle = field / 'settle-50-45.csv'
check(settle, 50, 480, 45, 1, 511)
assert settle.read_text().splitlines()[:272] == (field / 'wall-50-45.csv').read_text().splitlines()
with (field / 'legacy-50.csv').open() as f:
    legacy = list(csv.DictReader(f))
assert len(legacy) == 271
for i, row in enumerate(legacy):
    assert abs(float(row['time_s'])-i/60) < 1.e-9 and int(row['count']) == 2560
    assert int(row['inside_ml']) == 8*(int(row['in_count'])-int(row['out_count']))
table = io.StringIO()
writer = csv.writer(table, lineterminator='\n')
writer.writerow(['run', 'spacing_mm', 'hz', 'angle_deg', 'pressure_wall', 'inside_ml',
                 'above_rim_ml', 'static_limit_ml', 'inside_minus_limit_ml',
                 'mean_reaction_last_half_s_N', 'equivalent_load_g', 'retries'])
writer.writerows(summary)
if args.audit:
    assert table.getvalue() == (field / 'summary.csv').read_text()
    print('Tilt series, crossing counts, geometry, force and summary OK')
else:
    (output / 'summary.csv').write_text(table.getvalue(), encoding='utf-8')
    page = (lab / 'index.html').read_text(encoding='utf-8')
    payload = json.dumps(captures, separators=(',', ':'))
    (output / 'Naklon.html').write_text(page.replace('__CAPTURES__', payload), encoding='utf-8')
