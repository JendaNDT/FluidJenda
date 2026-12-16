"""Time zero is the release frame. Keep the final held mean at zero only."""
from pathlib import Path
from series import audit, build, runs, hold, filename, duration, hz
from Lab.Hold.web import pack_sections, render_player

extra = ('shift_mm','min_mm','gap_min_mm')


def pack(data):
    result = {}
    for (d,r), rows in data.items():
        path = runs/(filename(d,r)+'.bin')
        sections = pack_sections(d,rows,path,extra,hold.release,last=hold.release+duration*hz)
        result[d+str(r)] = sections[hold.release:]
    return result


if __name__ == '__main__':
    render_player(Path(__file__).with_name('index.html'), build/'Klesani.html', pack(audit(runs)))
