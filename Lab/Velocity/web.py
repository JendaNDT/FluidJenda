"""Pack the measured cross sections of both branches on a free-motion clock."""
from pathlib import Path
from series import archive, audit, build, cases, branches, control_folder, end, filename, runs, trip
from Lab.Hold.web import crop, render_player, sections


def images(d,r,b):
    # The common frame is the final instant of the extended hold. The
    # archived controls supply the no-intervention branch after release.
    before = sections(runs/f'{d}-{r}.csv.bin',301+trip.release)
    original = sections(control_folder(d)/f'{r}-still.csv.bin',trip.end)
    assert before[-trip.release:]==original[:trip.release]
    if b=='keep':
        replay, = sections(
            runs/(filename(d,r,'check')+'.bin'),1)
        assert replay==original[trip.release]
        free = original[trip.release:]
    else:
        free = sections(runs/(filename(d,r,'zero')+'.bin'),end)
    return [before[-1],*free]


def pack(data,steps,initial):
    result = {}
    for d,r in cases:
        for b in branches:
            key = d,r,b
            trace = []
            for row,raw in zip(data[key],images(*key),strict=True):
                part = {k:row[k] for k in ('shift_mm','velocity_mm_s','layer_mm_s','rms_mm_s',
                                            'bottom_N','top_N','water_N','contact_N','density_N')}
                trace.append(dict(part,section=crop(raw)))
            result.setdefault(b,{}).setdefault(r,{})[d] = dict(rows=trace,steps=steps[key])
    return result


if __name__=='__main__':
    groups = audit(runs)
    assert groups==audit(archive)
    render_player(Path(__file__).with_name('index.html'),build/'Rychlosti.html',pack(*groups))
