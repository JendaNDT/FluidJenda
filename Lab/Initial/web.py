"""Pack the eight time-aligned slices, motion and spacing measurements."""
from pathlib import Path
from series import audit, build, runs, filename, minima, peaks, release
from Lab.Hold.web import pack_sections, render_player


def pack(data):
    return {f'{d}{r}{s}': pack_sections(d, rows, runs/(filename(d,r,s)+'.bin'), minima+peaks, release)
            for (d,r,s), rows in data.items()}


if __name__ == '__main__':
    data = pack(audit(runs))
    output = build/'OdPocatku.html'
    render_player(Path(__file__).with_name('index.html'), output, data)
