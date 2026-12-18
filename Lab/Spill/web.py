"""Build the WASM hands-on mode and attach the independent CPU recordings."""
import base64
import json
from pathlib import Path
import struct
import subprocess
import sys
from series import build, repo, check

lab = Path(__file__).resolve().parent
core = repo/'Plugins/FluidJenda/Source/FluidJendaCore'
wasm = build/'spill.wasm'
build.mkdir(exist_ok=True, parents=True)
subprocess.run([sys.executable, '-m', 'ziglang', 'c++', '-target', 'wasm32-wasi',
                '-std=c++17', '-O3', '-s', '-fno-exceptions', '-fno-rtti', '-mexec-model=reactor',
                '-DFLUIDJENDACORE_API=', '-I', core/'Public', '-Wl,--export=start', '-Wl,--export=advance',
                lab/'Web.cpp', *[core/'Private'/f for f in ('Particles.cpp','Viscosity.cpp','Capillarity.cpp', 'OpenVessel.cpp', 'HingedVessel.cpp')],
                '-o', wasm], check=True)


def encode(data, count):
    offset = 0
    frames = []
    for frame in range(count):
        start = offset
        while True:
            x = struct.unpack_from('<H', data, offset)[0]
            offset += 2
            if x == 65535:
                break
            z, depth = struct.unpack_from('<HB', data, offset)
            assert x >> 13 <= 2 and x & 8191 <= 6000 and z <= 5000 and depth <= 240
            offset += 3
        frames.append(base64.b64encode(data[start:offset-2]).decode('ascii'))
    assert offset == len(data)
    return frames


series, _ = check(build/'series', False)
recordings = {}
fields = ('time_s', 'angle_deg', 'inside_ml', 'transit_ml', 'basin_ml', 'limit_ml', 'water_Nm',
          'free', 'omega_rad_s', 'water_N', 'drive_Nm')
for tag, rows in series.items():
    samples = [[round(row[k], 6) for k in fields] for row in rows[::2]]
    frames = encode((build/'series'/(tag+'.csv.bin')).read_bytes(), len(samples))
    recordings[tag] = dict(points=samples, frames=frames)
page = (lab/'index.html').read_text(encoding='utf-8')
page = page.replace('__WASM__', base64.b64encode(wasm.read_bytes()).decode('ascii'))
page = page.replace('__CAPTURES__', json.dumps(recordings, separators=(',', ':')))
(build/'Odtok.html').write_text(page, encoding='utf-8')
