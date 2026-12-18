"""Cross-platform regression for short and full recordings."""
import csv
import math
from pathlib import Path
import sys

CASES = 'oil fine half inverted shake rest stir honey stirFine stirHalf'.split()


def read(root, name):
    with (root/name/'series.csv').open() as f:
        rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
    if len(rows) not in (21, 601):
        raise ValueError(f'{name} incomplete')
    water, other = ((.5, .18) if name in CASES[:5] else
                    (.318, .082) if name == 'honey' else (.3, .1))
    for i, row in enumerate(rows):
        if not (all(map(math.isfinite, row.values())) and row['time_s'] == i/10
                and abs(row['water_kg']-water) < 1e-9
                and abs(row['other_kg']+row['reserve_kg']-other) < 1e-9
                and 0 <= row['mean'] <= 1 and 0 <= row['variance'] <= .25):
            raise ValueError(f'{name} invalid sample {i}')
    return rows


if __name__ == '__main__':
    a, b = map(Path, sys.argv[1:])
    for name in CASES:
        left, right = read(a, name), read(b, name)
        for i, (x, y) in enumerate(zip(left, right, strict=True)):
            for key, eps in [('below_ml', .1), ('center_mm', .1), ('liquid_ml', .01),
                             ('mean', 1e-8), ('reserve_kg', 1e-9), ('variance', 1e-5)]:
                if abs(x[key]-y[key]) > eps:
                    raise ValueError(f'{name} {i} {key} {x[key]} vs {y[key]}')
        print(name, len(left), 'samples OK')
