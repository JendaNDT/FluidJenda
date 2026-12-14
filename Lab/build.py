"""Build the self-contained preview with Python 3 and ziglang==0.14.1."""
import base64
import csv
import json
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
root = lab.parent
core = root / 'Plugins/FluidJenda/Source/FluidJendaCore'


def comparison_data():
    """Use the same recorded measurements in the offline and hosted views."""
    groups = {}
    for name in ('ValleyRuns', 'ValleyGrids', 'ValleyTimings', 'ValleyRoutes'):
        path = root / 'Tests/Reference' / (name + '.csv')
        with path.open(encoding='utf-8', newline='') as source:
            for row in csv.DictReader(source):
                sample = groups.setdefault(row['case'], {}).setdefault(float(row['dx_m']), {})
                if name == 'ValleyRoutes':
                    sample[row['route']] = [float(t) for t in row['transitions_s'].split('|') if t]
                elif name == 'ValleyRuns':
                    sample.update(B=100*float(row['Bmax_m']), C=100*float(row['Cmax_m']),
                                  volume=float(row['crossed_m3']))
                elif name == 'ValleyGrids':
                    sample.update(peak=float(row['Qpeak_m3_s']), area=float(row['wet_max_m2']))
                else:
                    sample['seconds'] = float(row['median_s'])
    data = {case: [groups[case][dx] for dx in (1, .5, .25)] for case in ('closed', 'pulse20', 'breach')}
    for samples in data.values():
        for sample in samples:
            if sample.keys() != {'B', 'C', 'volume', 'peak', 'area', 'seconds', 'B20', 'C20', 'B30', 'C30'}:
                raise ValueError('Missing or inconsistent valley measurements')
    return json.dumps(data, allow_nan=False, separators=(',', ':'))


def ford_data():
    reference = root / 'Tests/Reference'
    with (reference / 'FordSummary.csv').open(encoding='utf-8', newline='') as source:
        samples = {float(row['dx_m']): row for row in csv.DictReader(source) if row['domain'] == 'local'}
    with (reference / 'BedSummary.csv').open(encoding='utf-8', newline='') as source:
        bed = {(row['domain'], float(row['dx_m'])): row for row in csv.DictReader(source)}

    def trace_file(name):
        with (reference / name).open(encoding='utf-8', newline='') as source:
            rows = list(csv.DictReader(source))
        if [int(row['tick']) for row in rows] != list(range(601)):
            raise ValueError(f'Missing measurements in {name}')
        return rows

    def series(sample, rows, key):
        depths = [round(100*float(row[key]), 5) for row in rows]
        events = {limit: [round(10*float(sample[f'{action}{limit}_s']))
                          for action in ('close', 'below', 'open')] for limit in (20, 30)}
        grid = dict(cm=100*float(sample['dx_m']), depths=depths, events=events)
        if 'time_s' in sample:
            grid['seconds'] = float(sample['time_s'])
        return grid

    trace, controls = trace_file('FordTrace.csv'), trace_file('BedTrace.csv')
    grids = [series(samples[dx], trace, f'B_{int(1000*dx)}mm_m') for dx in (.5, .25, .125)]
    parent = series(bed['parent', .125], controls, 'parent_m')
    fixed = [series(bed['fixed', .25], controls, 'fixed250_m'),
             series(bed['parent_fixed', .125], controls, 'parent_fixed_m'),
             series(bed['fixed', .125], controls, 'fixed125_m')]
    rates = [float(row['Q_m3_s']) for row in trace[1:201]]
    return json.dumps(dict(grids=grids, parent=parent, fixed=fixed, rates=rates),
                      allow_nan=False, separators=(',', ':'))


def drive_data():
    # Keep the phone data compact. Display rounding never decides a journey.
    data = {limit: {name: [] for name in ('coarse', 'parent', 'fine')} for limit in (20, 30)}
    with (root/'Tests/Reference/DriveTrace.csv').open(encoding='utf-8', newline='') as source:
        for r in csv.DictReader(source):
            series = data[int(r['limit_cm'])][r['grid']]
            if int(r['start_tick']) != len(series):
                raise ValueError('Missing or duplicate departure')
            depths = [round(10000*float(r['at_'+wheel+'_m'])) for wheel in ('fl', 'fr', 'rl', 'rr')]
            series.append([int(r['closed']), int(r['stopped']), round(1000*float(r['peak_s'])),
                           int(r['wheel']), *depths])
    if not all(len(rows) == 601 for grids in data.values() for rows in grids.values()):
        raise ValueError('Incomplete drive series')
    return json.dumps({k:list(v.values()) for k,v in data.items()}, separators=(',', ':'))


out = root / 'build/web'
out.mkdir(parents=True, exist_ok=True)
wasm = out / 'valley.wasm'
exports = 'forecastStart forecastStep fordStep reset advance gate breach measure terrain ramp pulse road drive pack buffer unpack'.split()
subprocess.run([sys.executable, '-m', 'ziglang', 'c++', '-target', 'wasm32-wasi',
                '-std=c++17', '-O3', '-s', '-fno-exceptions', '-fno-rtti', '-mexec-model=reactor',
                '-DFLUIDJENDACORE_API=', '-I', core / 'Public',
                *['-Wl,--export=' + name for name in exports],
                lab / 'Web.cpp', lab / 'Channel.cpp', lab / 'Valley.cpp', lab / 'Checkpoint.cpp', core / 'Private/Flow.cpp',
                '-o', wasm], check=True)
template = (lab / 'index.html').read_text(encoding='utf-8')
assert template.count('__WASM__') == template.count('__MEASUREMENTS__') == 1
template = template.replace('__MEASUREMENTS__', comparison_data())
ford = (lab / 'Ford.js').read_text(encoding='utf-8')
assert template.count('__FORD_SCRIPT__') == ford.count('__FORD_DATA__') == 1
template = template.replace('__FORD_SCRIPT__', ford.replace('__FORD_DATA__', ford_data()))
drives = (lab / 'Drives.js').read_text(encoding='utf-8')
assert template.count('__DRIVE_SCRIPT__') == drives.count('__DRIVE_DATA__') == 1
template = template.replace('__DRIVE_SCRIPT__', drives.replace('__DRIVE_DATA__', drive_data()))
assert template.count('__FORECAST_SCRIPT__') == 1
template = template.replace('__FORECAST_SCRIPT__', (lab / 'Forecast.js').read_text(encoding='utf-8'))
compiled = template.replace('__WASM__', base64.b64encode(wasm.read_bytes()).decode('ascii'))
(out / 'FluidJenda.html').write_text(compiled, encoding='utf-8')
