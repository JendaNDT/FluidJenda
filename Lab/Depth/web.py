"""Pack the matched v39 and deep sections, aligned to the end of each approach."""
from pathlib import Path
from series import audit, build, runs, source, initial, match_controls, release
from Lab.Hold.web import pack_sections, render_player

extra = initial.minima+initial.peaks+('shift_mm','cover_mm')


def sections(d, r, lift):
    if lift:
        path = source(runs,d,r,lift)
    else:
        path = runs/f'control-{d}-{r}.csv'
        if not path.is_file():
            path = initial.runs/initial.filename(d,r,9)
        if not path.is_file() or not path.with_suffix('.csv.bin').is_file():
            raise FileNotFoundError('Run python3 Lab/Depth/series.py --controls for the v39 sections')
        match_controls(path,d,r)
    return path.with_suffix('.csv.bin')


def pack(data):
    return {f'{d}{r}{lift}': pack_sections(d,rows,sections(d,r,lift),extra,release)
            for (d,r,lift), rows in data.items()}


if __name__ == '__main__':
    render_player(Path(__file__).with_name('index.html'), build/'Hloubka.html', pack(audit(runs)))
