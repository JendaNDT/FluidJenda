"""Pack nearest-neighbour maps and full force traces for offline playback."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, runs, hz, branches

ticks = [*range(9), *range(12,hz+1,4)]
fields = ('water_N','contact_N','bottom_N','layer_mm_s','rms_mm_s','min_mm',
          'gap_min_mm','pairs_8','gap_pairs_8','pairs_6','below_ml')


def pack(direction, radius, pair):
    raw = (runs/f'{direction}-{radius}.csv.bin').read_bytes()
    offset = 0
    data = {b: [{k:round(row[k],8) for k in fields} for row in pair[b]] for b in branches}
    for t in ticks:
        for b in branches:
            row = pair[b][t]
            n = int(row['below_ml'])
            section = raw[offset:offset+7*n]
            assert len(section) == 7*n
            distances = []
            for x,y,z,distance in struct.iter_unpack('<HHBH',section):
                assert 0 <= x <= 1500 and 0 <= y <= 1500 and 48 <= z <= 138
                assert 0 <= distance <= 10000
                distances.append(distance/1000)
            # Map endpoints can have outside neighbours. The closest mapped
            # distance lies between the tank minimum and the in-gap minimum.
            assert row['min_mm']-.000501 <= min(distances) <= row['gap_min_mm']+.000501
            data[b][t]['view'] = base64.b64encode(section).decode('ascii')
            offset += 7*n
    assert offset == len(raw) and data['9'][0] == data['8'][0]
    return data


if __name__ == '__main__':
    data = {f'{d}{r}':pack(d,r,pair) for (d,r), pair in audit(runs).items()}
    output = build/'Dosah.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/',json.dumps(data,separators=(',',':'))), encoding='utf-8')
    print(output, output.stat().st_size)
