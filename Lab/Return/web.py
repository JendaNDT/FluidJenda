"""A single timeline includes the prescribed excursion, hold and free motion."""
from pathlib import Path
from statistics import fmean

from series import (archive, audit, back, build, directions, end, filename,
                    radii, release, runs)
from Lab.Hold.web import crop, render_player, sections


def pack_radius(r, data, steps):
    common = sections(runs/f'{r}.csv.bin',301)[-1]
    result = {}
    for p in directions:
        images = [common,*sections(runs/(filename(r,p)+'.bin'),end)]
        rows = data[r,p]
        trace = []
        for i,row in enumerate(rows):
            # One frame during the 300 ms excursion. During each subsequent
            # phase average at most 12 frames, never crossing a boundary.
            begin = i if i<=back else max(i-11,(back if i<=release else release)+1)
            recent = rows[begin:i+1]
            values = {k:round(fmean(v[k] for v in recent),7)
                      for k in ('water_N','bottom_N','top_N','layer_mm_s','contact_N','density_N')}
            trace.append(dict(values,shift_mm=row['shift_mm'],velocity_mm_s=row['velocity_mm_s'],
                              below_ml=row['below_ml'],section=crop(images[i])))
        result[p] = dict(rows=trace,steps=steps[r,p])
    return result


if __name__=='__main__':
    data,steps = audit(runs)
    assert (data,steps)==audit(archive)
    values = {r:pack_radius(r,data,steps) for r in radii}
    render_player(Path(__file__).with_name('index.html'),build/'Navrat.html',values)
