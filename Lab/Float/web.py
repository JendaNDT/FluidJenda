"""Pack the centre sections with their 3D measurements into an offline page."""
from pathlib import Path
import base64
import struct
import json
from series import runs, build, check, offset

lab = Path(__file__).resolve().parent


def capture(path, count):
    data = path.read_bytes()
    pos = 0
    frames = []
    for _ in range(count):
        start = pos
        while True:
            x, = struct.unpack_from('<H', data, pos)
            pos += 2
            if x == 65535:
                break
            z, depth = struct.unpack_from('<HB', data, pos)
            pos += 3
            assert x >> 13 <= 2 and x & 8191 <= 6000 and z <= 5000 and depth <= 240
        frames.append(base64.b64encode(data[start:pos-2]).decode('ascii'))
    assert pos == len(data)
    return frames


series, _ = check(runs)
recordings = {}
for key, data in series.items():
    wet = key.startswith('float')
    fields = ['time_s', 'angle_deg'] + (['centre_mm', 'force_N', 'torque_Nm'] if wet else
                                       ['inside_ml', 'transit_ml', 'basin_ml'])
    values = [[round(row[k], 6) for k in fields] for row in data[::2]]
    frames = capture(runs/(key+'.csv.bin'), len(values))
    recordings[key] = dict(values=values, frames=frames)
page = (lab/'index.html').read_text(encoding='utf-8')
page = page.replace('__DATA__', json.dumps(recordings, separators=(',', ':'))).replace('__OFFSET__', str(offset))
(build/'Plovani.html').write_text(page, encoding='utf-8')
