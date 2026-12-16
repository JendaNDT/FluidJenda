"""Bundle the 60 Hz measurements and 30 Hz slices for local playback."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, mean, runs

data = {}
for key, rows in audit(runs).items():
    raw = (runs/(key+'.csv.bin')).read_bytes()
    start = 0
    frames = []
    for _ in rows[::2]:
        end = start
        while struct.unpack_from('<H', raw, end)[0] != 65535:
            end += 5
        assert end > start
        frames.append(base64.b64encode(raw[start:end]).decode('ascii'))
        start = end+2
    assert start == len(raw)
    data[key] = dict(values=rows, frames=frames, force=mean(rows) if len(rows) == 145 else None)

template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
output = build/'Odpuzovani.html'
output.write_text(template.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
print(output, output.stat().st_size)
