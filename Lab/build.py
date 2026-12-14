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


out = root / 'build/web'
out.mkdir(parents=True, exist_ok=True)
wasm = out / 'valley.wasm'
exports = 'reset advance gate breach measure terrain ramp pulse road drive pack buffer unpack'.split()
subprocess.run([sys.executable, '-m', 'ziglang', 'c++', '-target', 'wasm32-wasi',
                '-std=c++17', '-O3', '-s', '-fno-exceptions', '-fno-rtti', '-mexec-model=reactor',
                '-DFLUIDJENDACORE_API=', '-I', core / 'Public',
                *['-Wl,--export=' + name for name in exports],
                lab / 'Web.cpp', lab / 'Valley.cpp', lab / 'Checkpoint.cpp', core / 'Private/Flow.cpp',
                '-o', wasm], check=True)
template = (lab / 'index.html').read_text(encoding='utf-8')
assert template.count('__WASM__') == template.count('__MEASUREMENTS__') == 1
template = template.replace('__MEASUREMENTS__', comparison_data())
compiled = template.replace('__WASM__', base64.b64encode(wasm.read_bytes()).decode('ascii'))
(out / 'FluidJenda.html').write_text(compiled, encoding='utf-8')
