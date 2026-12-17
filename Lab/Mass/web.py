"""Offline dashboard. All three cross sections have the same size and scale."""
import base64
from pathlib import Path
from statistics import fmean
from struct import iter_unpack, pack
from series import archive, audit, build, cases, filename, frames, masses, runs, sink
from Lab.Hold.web import render_player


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
    for x,z in iter_unpack('<HH',raw):
        assert x <= 3300 and z <= 3600
        if 1300 <= x <= 2000 and z <= 800:
            selected.extend(pack('<HH',x-1300,z))
    assert selected
    return base64.b64encode(selected).decode('ascii')


def trace(rows, images, held):
    assert len(rows)==len(images)==frames+1
    result = []
    for i, row in enumerate(rows):
        # A new averaging window starts with the first free impulse.
        recent = rows[max(1,i-11):i+1] if i else held
        avg = {k:round(fmean(a[k] for a in recent),7)
               for k in ('bottom_N','top_N','water_N','layer_mm_s')}
        result.append(dict(avg,shift_mm=row['shift_mm'],velocity_mm_s=row['velocity_mm_s'],
                           section=crop(images[i])))
    return result


def pack_case(d,r,data,impulses):
    control = sink.inspect(sink.archive,d,r)
    start = sink.release(d)
    held = control[start-11:start+1]
    bin_name = sink.filename(d,r)+'.bin'
    # Verify both the held section and the first newly branched heavy section
    # before reusing v41. Compare all recorded data, prior to cropping.
    source = sink.runs/bin_name
    if not source.exists():
        raise FileNotFoundError('Regenerate the v41 control slices with python3 Lab/Sinking/series.py')
    old = sections(source,301+frames)
    prefix = sections(runs/bin_name,301)
    assert prefix == old[:301]
    trajectory = {}
    for g in masses:
        raw = sections(runs/(filename(d,r,g)+'.bin'),1 if g==2356 else frames)
        if g==2356:
            assert raw[0] == old[301]
            raw = old[301:]
        key = d,r,g
        trajectory[g] = dict(rows=trace(data[key],[prefix[-1],*raw],held),steps=impulses[key])
    return trajectory


if __name__ == '__main__':
    data, impulses = audit(runs)
    saved, saved_impulses = audit(archive)
    assert data == saved and impulses == saved_impulses
    values = {d+str(r):pack_case(d,r,data,impulses) for d,r in cases}
    render_player(Path(__file__).with_name('index.html'),build/'Hmotnost.html',values)
