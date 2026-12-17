"""Pack both sets of measured cross sections, with one common playback clock."""
from pathlib import Path
from series import archive, audit, build, runs, trip
from Lab.Return.web import pack_radius, render_player


def pack(groups):
    values = {}
    for d,folder in [('down',trip.runs),('up',runs)]:
        data,steps = groups[d]
        values[d] = {r:pack_radius(r,data,steps,folder) for r in trip.radii}
    return values


if __name__=='__main__':
    groups = audit(runs)
    assert groups==audit(archive)
    assert groups['down']==trip.audit(trip.runs)
    render_player(Path(__file__).with_name('index.html'),build/'Prijezd.html',pack(groups))
