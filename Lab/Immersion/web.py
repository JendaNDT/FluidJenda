"""Build the portable web experiment from the same C++ core as the tests."""
import base64
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
repo = lab.parents[1]
core = repo/'Plugins/FluidJenda/Source/FluidJendaCore'
out = repo/'build/dip'
out.mkdir(parents=True,exist_ok=True)
wasm = out/'immersion.wasm'
subprocess.run([sys.executable,'-m','ziglang','c++','-target','wasm32-wasi',
    '-std=c++17','-O3','-s','-fno-exceptions','-fno-rtti','-mexec-model=reactor',
    '-DFLUIDJENDACORE_API=','-I',core/'Public',
    *['-Wl,--export='+n for n in ('prepare','rows','startPour','nextPour')],
    lab/'Web.cpp',*[core/'Private'/name for name in
    ('Particles.cpp','Viscosity.cpp','Capillarity.cpp','Flow.cpp','SurfaceExchange.cpp','Immersion.cpp')],'-o',wasm],check=True)
source = (lab/'index.html').read_text(encoding='utf-8')
(out/'Ponor.html').write_text(source.replace('__WASM__',base64.b64encode(wasm.read_bytes()).decode('ascii')),
                             encoding='utf-8')
