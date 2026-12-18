"""Pack the recorded 3D sample coordinates and measurements for offline replay."""
import base64
import csv
import json
import math
from pathlib import Path
import sys


def load(prefix):
    coords = prefix.with_suffix('.bin').read_bytes()
    with prefix.with_suffix('.csv').open(encoding='ascii', newline='') as f:
        rows = list(csv.DictReader(f))
    runs = []
    offset = 0
    if len(rows) != 8 * 81:
        raise ValueError('Expected eight recordings with 81 frames each')
    for index, row in enumerate(rows):
        run, frame = divmod(index, 81)
        scene, mode = divmod(run, 2)
        if (int(row['scene']), int(row['on'])) != (scene, mode):
            raise ValueError('Incorrect order of runs')
        count = int(row['count'])
        expected = 272 if scene == 3 else 276
        if not (count == expected and math.isclose(float(row['time_ms']), frame * .475)
                and float(row['volume_uL']) == count / 512
                and float(row['mass_mg']) == count / 512):
            raise ValueError(f'Bad balance or clock at frame {index}')
        if not frame:
            runs.append([])
        runs[-1].append([offset, count] + [float(row[key]) for key in
            ('target_deg', 'ideal_radius_mm', 'ideal_height_mm', 'radius_mm', 'height_mm',
             'apparent_deg', 'neck', 'width_mm', 'components')])
        offset += 9 * count
    if offset != len(coords):
        raise ValueError('Position file has the wrong length')
    return json.dumps(runs, separators=(',', ':'), allow_nan=False), base64.b64encode(coords).decode('ascii')


if __name__ == '__main__':
    data, samples = load(Path(sys.argv[1]))
    template = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    Path(sys.argv[2]).write_text(template.replace('__DATA__', data).replace('__SAMPLES__', samples),
                                 encoding='utf-8')
