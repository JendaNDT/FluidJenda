"""Pack only matched stops, extended rest and filling into a single offline file."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, cases, fills, holds, runs, scans, stops


def pack(key, rows):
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
    if key in scans:
        records = list(stops(key, rows))
    else:
        first = 24+18*holds[key][3] if key in holds else 0
        records = [dict(rows[i], frame=i) for i in range(first, len(rows), 2)]
    fields = ['base_mm', 'water_N', 'reference_N', 'below_ml', 'order', 'flat_N',
              'angle_deg', 'inside_ml', 'delivered_ml', 'from_bath_ml', 'low_mm']
    result = []
    for r in records:
        i = r['frame']
        value = {k: round(r[k], 6) for k in fields if k in r}
        value['image'] = frames[i//2]
        value['frame'] = i
        result.append(value)
    return dict(mm=cases[key][0], rows=result)


if __name__ == '__main__':
    data = {k: pack(k, v) for k, v in audit(runs).items()}
    output = build/'Vrstvy.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)
