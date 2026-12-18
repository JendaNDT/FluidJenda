"""One offline app, native physics compiled to WASM and recorded flume measurements."""
import base64
import csv
import json
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
repo = lab.parents[1]
core = repo/'Plugins/FluidJenda/Source/FluidJendaCore'
out = repo/'build/hybrid'
out.mkdir(parents=True,exist_ok=True)
wasm = out/'carry.wasm'
subprocess.run([sys.executable,'-m','ziglang','c++','-target','wasm32-wasi',
    '-std=c++17','-O3','-s','-fno-exceptions','-fno-rtti','-mexec-model=reactor',
    '-DFLUIDJENDACORE_API=','-I',core/'Public',
    *['-Wl,--export='+n for n in ('prepare','scoop','advance','snapshot')],
    lab/'Web.cpp',*[core/'Private'/name for name in ('Particles.cpp','Viscosity.cpp','Capillarity.cpp','Flow.cpp','SurfaceExchange.cpp')],
    '-o',wasm],check=True)
results = repo/'docs/protokoly/vymena'
waves = {}
for file in ['flume.csv','trace.csv']:
    with (results/file).open() as f:
        for r in csv.DictReader(f):
            key = r['samples_per_m']+'-'+r['mode']+'-'+r['mirror']
            if file=='flume.csv':
                waves[key] = dict(T=float(r['ideal_s']),period=float(r['measured_s']),
                                  rms=float(r['rms']),amplitude=float(r['modal_T']),trace=[])
            else:
                waves[key]['trace'].append(round(float(r['modal']),6))
if len(waves)!=8 or not all(len(w['trace'])>120*w['T'] for w in waves.values()):
    raise ValueError('incomplete wave comparison')
source = (lab/'index.html').read_text(encoding='utf-8')
(out/'Prenos.html').write_text(source.replace('__WASM__',base64.b64encode(wasm.read_bytes()).decode('ascii'))
                              .replace('/*WAVES*/null',json.dumps(waves,separators=(',',':'))),encoding='utf-8')
