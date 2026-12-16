"""Pack recorded trajectories and particle frames into one local HTML file."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, cases, fill, motion, read, ref, runs

audit(runs)
data = {}
for key, spec in cases.items():
    values = read(runs, key)
    rows = values[::2]
    if len(values) % 2 == 0:
        rows.append(values[-1])
    record = dict(spec=spec, values=rows, kind='ref' if key in ref else 'fill' if key in fill else 'motion')
    if key not in motion:
        record['loss'] = next((v['time_s'] for v in values if v['reserve_g'] <= 1e-8), -1)
    if key not in ref:
        particles = (runs/(key+'.csv.bin')).read_bytes()
        start = 0
        frames = []
        for r in rows:
            end = start
            while struct.unpack_from('<H', particles, end)[0] != 65535:
                end += 5
            if key in motion:
                assert end-start == 5*r['particles']
            frames.append(base64.b64encode(particles[start:end]).decode('ascii'))
            start = end+2
        assert start == len(particles)
        record['frames'] = frames
    data[key] = record

template = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
output = build/'Plneni.html'
output.write_text(template.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
print(output, output.stat().st_size)
