"""Build the self-contained preview with Python 3 and ziglang==0.14.1."""
import base64
from pathlib import Path
import subprocess
import sys

lab = Path(__file__).resolve().parent
root = lab.parent
core = root / 'Plugins/FluidJenda/Source/FluidJendaCore'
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
assert template.count('__WASM__') == 1
compiled = template.replace('__WASM__', base64.b64encode(wasm.read_bytes()).decode('ascii'))
(out / 'FluidJenda.html').write_text(compiled, encoding='utf-8')
