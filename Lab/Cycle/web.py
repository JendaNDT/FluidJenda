"""Pack full time-series statistics and 30 Hz slices into a local player."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, cycles, pairs, pushes, read, runs, validate_cycle

audit(runs)
data = {}
for key, params in {**cycles, **pushes}.items():
    values = read(runs, key)
    record = dict(spec=params, values=values[::2])
    if key in cycles:
        record['means'] = validate_cycle(key, values, params)
    raw = (runs/(key+'.csv.bin')).read_bytes()
    start = 0
    frames = []
    for _ in record['values']:
        end = start
        while struct.unpack_from('<H', raw, end)[0] != 65535:
            end += 5
        assert end > start
        frames.append(base64.b64encode(raw[start:end]).decode('ascii'))
        start = end+2
    assert start == len(raw)
    record['frames'] = frames
    data[key] = record

template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
output = build/'Cyklus.html'
output.write_text(template.replace('/*DATA*/', json.dumps(data, separators=(',', ':')))
                  .replace('/*PAIRS*/', json.dumps(pairs)), encoding='utf-8')
print(output, output.stat().st_size)
