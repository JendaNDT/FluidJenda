"""Pack the chart, measurements and 30 Hz slices for offline viewing."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, cases, read, runs

audit(runs)
data = {}
for key, spec in cases.items():
    values = read(runs, key)
    kind, mode, mm, target, shift = spec
    key_mean = 'water_N' if kind == 'fill' else 'force_N'
    avg = sum(v[key_mean] for v in values[-18:])/18
    record = dict(spec=spec, values=values[::2], avg=avg)
    if kind != 'probe':
        raw = (runs/(key+'.csv.bin')).read_bytes()
        start = 0
        frames = []
        for v in record['values']:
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
output = build/'Tlak.html'
output.write_text(template.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
print(output, output.stat().st_size)
