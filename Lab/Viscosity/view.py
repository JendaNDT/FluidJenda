"""Pack the native Run.cpp recordings into one offline HTML file."""
import base64
import csv
import json
import math
from pathlib import Path
import sys


def load(prefix):
    particles = prefix.with_suffix('.bin').read_bytes()
    with prefix.with_suffix('.csv').open(encoding='ascii', newline='') as f:
        rows = list(csv.DictReader(f))
    runs = {}
    i = 0
    for scene, frames in [('drain', 25), ('ramp', 13), ('pour', 61), ('stop', 25)]:
        runs[scene] = []
        for fluid, mass in enumerate([.4, .36, .568], start=1):
            for mode in (0, 1):
                series = []
                for frame in range(frames):
                    row = rows[i]
                    if (row['scene'], int(row['id']), int(row['viscosity'])) != (scene, fluid, mode):
                        raise ValueError(f'Unexpected series at sample {i}')
                    t, a, source, transit, received, x, v, energy, m = [
                        float(row[k]) for k in ('time_s', 'angle_deg', 'source_ml', 'transit_ml',
                                                'received_ml', 'travel_m', 'vx_m_s', 'energy_J', 'mass_kg')]
                    if not (math.isclose(t, frame / 30) and source + transit + received == 400
                            and min(source, transit, received, energy) >= 0 and math.isclose(m, mass)):
                        raise ValueError(f'Invalid balance or clock at sample {i}')
                    value = x * 100 if scene == 'ramp' else v * 100 if scene == 'stop' else received
                    series.append([i, a, source, transit, value])
                    i += 1
                runs[scene].append(series)
    if i != len(rows) or i * 400 * 4 != len(particles):
        raise ValueError('Positions and measurements differ in length')
    return json.dumps(runs, separators=(',', ':'), allow_nan=False), base64.b64encode(particles).decode('ascii')


if __name__ == '__main__':
    data, samples = load(Path(sys.argv[1]))
    template = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    Path(sys.argv[2]).write_text(template.replace('__DATA__', data).replace('__SAMPLES__', samples),
                                 encoding='utf-8')
