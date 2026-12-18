"""Portable, offline build of the jug experiment. Requires ziglang 0.14.1."""
import base64
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
repo = lab.parents[1]
core = repo/'Plugins/FluidJenda/Source/FluidJendaCore'
out = repo/'build/pbf'
out.mkdir(parents=True,exist_ok=True)
wasm = out/'particles.wasm'
subprocess.run([sys.executable,'-m','ziglang','c++','-target','wasm32-wasi',
    '-std=c++17','-O3','-s','-fno-exceptions','-fno-rtti','-mexec-model=reactor',
    '-DFLUIDJENDACORE_API=','-I',core/'Public',
    *['-Wl,--export='+n for n in ('jugReset','jugStep','jugView')],
    lab/'Web.cpp',core/'Private/Particles.cpp',core/'Private/Viscosity.cpp',core/'Private/Capillarity.cpp','-o',wasm],check=True)
source = (lab/'jug.html').read_text(encoding='utf-8')
(out/'Prelevani.html').write_text(source.replace('__WASM__',base64.b64encode(wasm.read_bytes()).decode('ascii')),encoding='utf-8')
