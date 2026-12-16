"""Pack particle sections and force averages for offline playback."""
import base64
import json
from pathlib import Path
from statistics import fmean
import struct
from series import audit, build, runs


def pack(radius, rows):
    raw = (runs/f'gap-{radius}.csv.bin').read_bytes()
    start = 0
    result = []
    fields = ('water_N', 'error_N', 'bottom_N', 'top_N', 'density_N', 'contact_N',
              'bottom_Pa', 'top_Pa', 'bottom_error_N', 'top_error_N')
    for i in range(0, len(rows), 2):
        end = start
        while struct.unpack_from('<H', raw, end)[0] != 65535:
            end += 5
        assert end > start
        img = base64.b64encode(raw[start:end]).decode('ascii')
        start = end+2
        values = {k: round(rows[i][k], 6) for k in ('gap_mm', 'velocity_mm_s', 'central_ml')}
        if i:
            interval = rows[max(1, i-11):i+1]
            values.update({k: round(fmean(a[k] for a in interval), 6) for k in fields})
        result.append(dict(values, image=img))
    assert start == len(raw)
    return result


if __name__ == '__main__':
    data = {k: pack(k, v) for k, v in audit(runs).items()}
    output = build/'Mezera.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)
