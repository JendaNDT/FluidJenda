"""Pack the eight time-aligned slices, motion and spacing measurements."""
import json
from pathlib import Path
from series import audit, build, runs, filename, minima, peaks, release
from Lab.Hold.web import pack_sections


def pack(data):
    return {f'{d}{r}{s}': pack_sections(d, rows, runs/(filename(d,r,s)+'.bin'), minima+peaks, release)
            for (d,r,s), rows in data.items()}


if __name__ == '__main__':
    data = pack(audit(runs))
    output = build/'OdPocatku.html'
    html = Path(__file__).with_name('index.html').read_text(encoding='utf-8')
    output.write_text(html.replace('/*DATA*/', json.dumps(data, separators=(',', ':'))), encoding='utf-8')
    print(output, output.stat().st_size)
