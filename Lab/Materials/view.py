"""Generate a self-contained desktop viewer from MaterialTests Immersion CSV."""
import csv
import json
from math import isclose, isfinite
from pathlib import Path
import sys


def load(path):
    runs = [[], [], []]
    with path.open(newline='', encoding='utf-8-sig') as source:
        for record in csv.DictReader(source):
            index = int(record['id']) - 1
            if index not in range(len(runs)):
                raise ValueError('unknown preset')
            run = runs[index]
            if not isclose(float(record['time_s']), len(run) / 60):
                raise ValueError('missing or unordered frame')
            row = [float(record[k]) for k in ('density_kg_m3', 'bottom_m', 'surface_m',
                                              'buoyancy_N', 'weight_N', 'drag_N')]
            if not all(map(isfinite, row)) or (run and row[0] != run[0][0]):
                raise ValueError('invalid sample')
            run.append(row)
    if any(len(r) != 181 for r in runs):
        raise ValueError('expected three runs with 181 frames each')
    return runs


if __name__ == '__main__':
    data = load(Path(sys.argv[1]))
    template = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    Path(sys.argv[2]).write_text(template.replace('__RUNS__', json.dumps(data, separators=(',', ':'))),
                                 encoding='utf-8')
