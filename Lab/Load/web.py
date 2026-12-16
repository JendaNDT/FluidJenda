"""Pack the centre sections with their 3D measurements into an offline page."""
from pathlib import Path
import base64
import struct
import json
from series import runs, build, check, cases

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
            assert x >> 13 <= 3 and x & 8191 <= 3600 and z <= 3600 and depth <= 240
        frames.append(base64.b64encode(data[start:pos-2]).decode('ascii'))
    assert pos == len(data)
    return frames


series, _ = check(runs)
recordings = {}
for key, data in series.items():
    values = [{k: round(v, 6) for k, v in row.items()} for row in data[::2]]
    frames = capture(runs/(key+'.csv.bin'), len(values))
    recordings[key] = dict(values=values, frames=frames, spec=cases[key])
page = (lab/'index.html').read_text(encoding='utf-8')
page = page.replace('__DATA__', json.dumps(recordings, separators=(',', ':')))
(build/'Napln.html').write_text(page, encoding='utf-8')
