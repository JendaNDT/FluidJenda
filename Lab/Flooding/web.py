"""Generate local, synchronized playback. Chart values and particle slices share timestamps."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, runs


def pack(radius, rows):
    raw = (runs/f'fill-{radius}.csv.bin').read_bytes()
    start = entered = left = 0
    stop = False
    result = []
    fields = ('time_s', 'angle_deg', 'base_mm', 'low_mm', 'high_mm', 'delivered_ml',
              'from_feed_ml', 'from_bath_ml', 'inside_ml', 'outside_ml', 'far_mm', 'level_mm',
              'envelope_ml', 'shell_ml', 'central_ml', 'static_net_N', 'particles')
    for i, row in enumerate(rows):
        entered += row['entered_ml']
        left += row['left_ml']
        stop |= row['stop_N'] > 0
        if i % 2:
            continue
        end = start
        while struct.unpack_from('<H', raw, end)[0] != 65535:
            end += 5
        assert end > start
        img = base64.b64encode(raw[start:end]).decode('ascii')
        start = end+2
        value = {k: round(row[k], 6) for k in fields}
        result.append(dict(value, image=img, entered=entered, left=left, stop=stop))
    assert start == len(raw)
    return result


if __name__ == '__main__':
    data = {k: pack(k, v) for k, v in audit(runs).items()}
    output = build/'Zaplaveni.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)
