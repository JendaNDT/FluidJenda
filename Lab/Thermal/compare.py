"""Validate all ten cycles and compare two independent recordings."""
import csv
import math
from pathlib import Path
import sys

CASES = ['equal', 'winter', 'melt', 'closed', 'open', 'boil']


def load(root, key):
    with (root/key/'series.csv').open() as f:
        rows = [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]
    if len(rows) != 601:
        raise ValueError(key)
    mass = 300 if key.startswith(('closed', 'open')) else 100
    for i, r in enumerate(rows):
        total = sum(r[k] for k in ('ice_g', 'liquid_g', 'film_g', 'mist_g', 'vapor_g', 'exit_g'))
        if not (r['time_s'] == i/10 and all(map(math.isfinite, r.values())) and
                abs(total-mass) < 1e-6 and abs(r['error_J']) <= 1e-6 and
                abs(r['error_kg']) < 1e-9 and 0 <= r['open_fraction'] <= 1):
            raise ValueError((key, i))
    if key.startswith(('closed', 'open')):
        for end in range(60, 601, 60):
            for col in ['evap_g', 'dew_g']:
                if rows[end][col] <= rows[end-60][col]:
                    raise ValueError((key, col, end))
    return rows


if __name__ == '__main__':
    a, b = map(Path, sys.argv[1:])
    for name in CASES:
        for hz in (20, 40):
            key = name+str(hz)
            for i, (x, y) in enumerate(zip(load(a, key), load(b, key), strict=True)):
                for k, v in x.items():
                    if not math.isclose(v, y[k], rel_tol=1e-9, abs_tol=1e-6 if k.endswith('_J') else 1e-8):
                        raise ValueError((key, i, k, v, y[k]))
            print(key, 'OK')
