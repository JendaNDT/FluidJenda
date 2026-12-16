"""Pack exact 480 Hz plots and measured plan views of particles in the gap."""
import base64
import json
from pathlib import Path
import struct
from series import audit, build, runs, hz, branches

ticks = [*range(9), *range(12,hz+1,4)]
fields = ('water_N','contact_N','density_N','bottom_N','top_N','layer_mm_s','rms_mm_s',
          'below_ml','on_block_ml','on_floor_ml')


def pack(direction, radius, pair):
    raw = (runs/f'{direction}-{radius}.csv.bin').read_bytes()
    offset = 0
    data = {b: [{k:round(row[k],8) for k in fields} for row in pair[b]] for b in branches}
    for t in ticks:
        for b in branches:
            n = int(pair[b][t]['below_ml'])
            section = raw[offset:offset+7*n]
            assert len(section) == 7*n
            if t == 0:
                coords = []
                for x,y,z,speed in struct.iter_unpack('<HHBH',section):
                    assert 0 <= x <= 1500 and 0 <= y <= 1500 and 48 <= z <= 138
                    assert b == 'keep' or speed == 0
                    coords.append((x,y,z))
                if b == 'keep':
                    before = coords
                else:
                    assert before == coords
            data[b][t]['view'] = base64.b64encode(section).decode('ascii')
            offset += 7*n
    assert offset == len(raw)
    return data


if __name__ == '__main__':
    data = {f'{d}{r}':pack(d,r,pair) for (d,r), pair in audit(runs, compare_paths=False).items()}
    output = build/'Restart.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/',json.dumps(data,separators=(',',':'))), encoding='utf-8')
    print(output, output.stat().st_size)
