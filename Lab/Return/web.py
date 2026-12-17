"""A single timeline includes the prescribed excursion, hold and free motion."""
from pathlib import Path
from statistics import fmean

if __package__:
    from . import series as trip
else:
    import series as trip
from Lab.Hold.web import crop, render_player, sections


def pack_radius(r, data, steps, folder=trip.runs):
    common = sections(folder/f'{r}.csv.bin',301)[-1]
    result = {}
    for p in trip.directions:
        images = [common,*sections(folder/(trip.filename(r,p)+'.bin'),trip.end)]
        rows = data[r,p]
        trace = []
        for i,row in enumerate(rows):
            # One frame during the 300 ms excursion. During each subsequent
            # phase average at most 12 frames, never crossing a boundary.
            begin = i if i<=trip.back else max(i-11,(trip.back if i<=trip.release else trip.release)+1)
            recent = rows[begin:i+1]
            values = {k:round(fmean(v[k] for v in recent),7)
                      for k in ('water_N','bottom_N','top_N','layer_mm_s','contact_N','density_N')}
            trace.append(dict(values,shift_mm=row['shift_mm'],velocity_mm_s=row['velocity_mm_s'],
                              below_ml=row['below_ml'],section=crop(images[i])))
        result[p] = dict(rows=trace,steps=steps[r,p])
    return result


if __name__=='__main__':
    data,steps = trip.audit(trip.runs)
    assert (data,steps)==trip.audit(trip.archive)
    values = {r:pack_radius(r,data,steps) for r in trip.radii}
    render_player(Path(__file__).with_name('index.html'),trip.build/'Navrat.html',values)
