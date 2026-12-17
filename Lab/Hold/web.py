"""Pack the measured central sections and synchronized 60 Hz traces."""
import base64
import json
from pathlib import Path
from statistics import fmean
import struct
if __package__:
    from .series import arrival, audit, build, end, runs
else:
    from series import arrival, audit, build, end, runs

instant = ('gap_mm', 'below_ml', 'velocity_mm_s', 'on_block_ml', 'on_floor_ml')
averaged = ('water_N', 'bottom_N', 'top_N', 'contact_N', 'density_N', 'rms_mm_s',
            'layer_mm_s', 'vertical_mm_s', 'outward_mm_s')


def pack(direction, radius, rows):
    return pack_sections(direction, rows, runs/f'{direction}-{radius}.csv.bin')


def pack_sections(direction, rows, path, extra=(), reset_after=None, *, last=end):
    raw = path.read_bytes()
    start = 0
    result = []
    first = arrival(direction)
    for i, row in enumerate(rows[first:]):
        pos = start
        while struct.unpack_from('<H', raw, pos)[0] != 65535:
            x, z = struct.unpack_from('<HH', raw, pos)
            assert x <= 3300 and z <= 3600
            pos += 4
        assert pos > start
        section = base64.b64encode(raw[start:pos]).decode('ascii')
        start = pos+2
        # The first snapshot is the very end of the approach. Thereafter
        # only samples since arrival enter the trailing 0.2 s averages.
        # A second boundary can keep held samples out of free-motion means.
        begin = reset_after+1 if reset_after is not None and i > reset_after else 1
        recent = rows[first+max(begin, i-11):first+i+1] if i else [row]
        values = {k: round(row[k], 6) for k in instant+extra}
        values.update({k: round(fmean(a[k] for a in recent), 6) for k in averaged})
        result.append(dict(values, section=section))
    assert start == len(raw) and len(result) == last+1
    return result


def sections(path, count):
    # The high bytes of both positive coordinates are below 15. Two 0xff
    # bytes therefore only appear together at the explicit slice delimiter.
    pieces = path.read_bytes().split(b'\xff\xff')
    assert len(pieces)==count+1 and pieces[-1]==b''
    assert all(p and len(p)%4==0 for p in pieces[:-1])
    return pieces[:-1]


def crop(raw):
    # 70 mm across the centre of the block, from the floor to z = 80 mm.
    selected = bytearray()
    for x,z in struct.iter_unpack('<HH',raw):
        assert x <= 3300 and z <= 3600
        if 1300 <= x <= 2000 and z <= 800:
            selected.extend(struct.pack('<HH',x-1300,z))
    assert selected
    return base64.b64encode(selected).decode('ascii')


def render_player(template, output, data):
    """Inline the shared controls, graph and styling for offline playback."""
    html = template.read_text(encoding='utf-8')
    for name in ('style.css', 'controls.js', 'format.js', 'graph.js', 'timeline.js', 'bindings.js',
                 'pair.css', 'slices.js', 'paired-graph.js'):
        if '/*'+name+'*/' not in html:
            continue
        content = Path(__file__).with_name('player').joinpath(name).read_text(encoding='utf-8')
        html = html.replace('/*'+name+'*/', content)
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)


if __name__ == '__main__':
    data = {f'{d}{r}': pack(d, r, v) for (d, r), v in audit(runs).items()}
    output = build/'Vydrz.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)
