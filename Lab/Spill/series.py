"""Reproduce the outflow and hinge captures, or check an archived run."""
import argparse
import csv
import io
import math
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
build = repo / 'build/spill'
archive = repo / 'docs/protokoly/odtok'


def cases():
    # tag, spacing (mm), ticks/s, fill (ml), angle (deg), wall, drive, render
    for angle in [30, 45, 60]:
        for rim in ['sphere', 'flush']:
            yield f'{rim}-{angle}', 10, 480, 1100, angle, rim, 'drive', True
    yield 'pressure-45', 10, 480, 1100, 45, 'pressure', 'drive', True
    for ml in [0, 600, 1100]:
        yield f'free-{ml}', 10, 480, ml, 45, 'flush', 'free', True
        yield f'half-free-{ml}', 10, 960, ml, 45, 'flush', 'free', False
    for rim in ['sphere', 'flush']:
        yield f'half-{rim}-45', 10, 960, 1100, 45, rim, 'drive', False
        yield f'settle-{rim}', 10, 480, 1100, 45, rim, 'settle', False
    yield 'fine', 5, 960, 1100, 45, 'flush', 'drive', True
    yield 'fine-sphere', 5, 960, 1100, 45, 'sphere', 'drive', True
    yield 'fine-settle', 5, 960, 1100, 45, 'flush', 'settle', False


def measure():
    out = build / 'series'
    out.mkdir(exist_ok=True, parents=True)
    name = 'SpillRuns.exe' if sys.platform == 'win32' else 'SpillRuns'
    exe = next(p / name for p in (repo / 'build/core/Release', repo / 'build/core') if (p / name).is_file())
    for tag, *params, render in cases():
        cmd = [exe, out / (tag+'.csv'), *map(str, params)]
        subprocess.run(cmd + (['slice'] if render else []), check=True)


def check(folder, full=True):
    if not __debug__:
        raise RuntimeError('Checks require Python assertions')
    result = {}
    table = io.StringIO()
    writer = csv.writer(table, lineterminator='\n')
    writer.writerow(['run', 'spacing_mm', 'hz', 'initial_ml', 'target_deg', 'wall', 'motion',
                     'end_s', 'inside_ml', 'basin_ml', 'transit_ml', 'static_limit_ml', 'first_edge_deg',
                     'first_basin_s', 'angle_at_4s_deg', 'zero_after_release_s',
                     'last_half_s_load_g', 'retries', 'max_balance_Nms'])
    for tag, mm, hz, ml, angle, rim, motion, render in cases():
        if not full and not render:
            continue
        with (folder / (tag+'.csv')).open() as f:
            rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
        assert len(rows) == {'free': 421, 'drive': 301, 'settle': 481}[motion], tag
        result[tag] = rows
        last_in = last_out = 0
        for i, v in enumerate(rows):
            assert all(map(math.isfinite, v.values())), (tag, i)
            assert abs(v['time_s']-i/60) < 1.e-9
            assert v['entries'] >= last_in and v['exits'] >= last_out
            last_in, last_out = v['entries'], v['exits']
            assert ml + (last_in-last_out)*(mm**3/1000) == v['inside_ml']
            volumes = [v[k] for k in ('inside_ml', 'transit_ml', 'basin_ml')]
            assert min(volumes) >= 0 and sum(volumes) == ml
            assert v['max_balance_Nms'] < 1.e-10
            assert v['free'] == int(motion == 'free' and i > 216)
            if v['free']:
                assert v['drive_Nm'] == 0
            else:
                u = max(0., min(1., (i/60-.4)/3))
                assert abs(v['angle_deg']-angle*u*u*(3-2*u)) < 1.e-8
            drop = 100*abs(math.tan(math.radians(v['angle_deg'])))
            height = 130-.5*drop if drop <= 130 else .5*130**2/drop
            assert abs(v['limit_ml'] - 10*height) < 1.e-7
        first = next((r['time_s']-3.6 for r in rows[217:] if r['free'] and r['angle_deg']<=0), -1)
        load = -sum(v['water_N'] for v in rows[-30:])*1000/(30*9.81)
        end = rows[-1]
        writer.writerow([tag, mm, hz, ml, angle, rim, motion, int(end['time_s']), end['inside_ml'],
                         end['basin_ml'], end['transit_ml'], round(end['limit_ml'], 3),
                         round(end['first_edge_deg'], 4), round(end['first_basin_s'], 6),
                         round(rows[240]['angle_deg'], 4), round(first, 5), round(load, 3),
                         int(sum(v['retries'] for v in rows)), end['max_balance_Nms']])
    for angle in [30, 45, 60]:
        a, b = [result[f'{rim}-{angle}'][-1] for rim in ('flush', 'sphere')]
        assert abs(a['inside_ml']-a['limit_ml']) < abs(b['inside_ml']-b['limit_ml'])
    assert result['fine'][-1]['inside_ml'] < result['fine-sphere'][-1]['inside_ml']
    assert result['free-1100'][:217] == result['flush-45'][:217]
    assert result['free-600'][240]['angle_deg'] < result['free-0'][240]['angle_deg']
    if full:
        for extended, short in [('settle-sphere', 'sphere-45'), ('settle-flush', 'flush-45'),
                                ('fine-settle', 'fine')]:
            assert result[extended][:301] == result[short], extended
        for ml in [0, 600, 1100]:
            coarse, fine = result[f'free-{ml}'], result[f'half-free-{ml}']
            assert abs(coarse[240]['angle_deg']-fine[240]['angle_deg']) < 2
            assert abs(coarse[-1]['inside_ml']-fine[-1]['inside_ml']) < 20
    return result, table.getvalue()


if __name__ == '__main__':
    args = argparse.ArgumentParser()
    args.add_argument('--audit', action='store_true', help='verify the committed captures without simulating')
    args.add_argument('--check', action='store_true', help='summarize existing local runs')
    options = args.parse_args()
    if options.audit:
        data, report = check(archive)
        assert (archive/'summary.csv').read_text() == report
    else:
        if not options.check:
            measure()
        data, report = check(build/'series')
        (build/'series/summary.csv').write_text(report)
    print(len(data), 'runs and balances checked')
