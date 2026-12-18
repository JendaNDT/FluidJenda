"""Cross-platform source timing and level checks, no bit-exact libm assumption."""
import csv
import math
from pathlib import Path
import sys

CASES = ['rain','walk','stream','weir','pitcher','dive','kettle']


def load(root, key):
    with (root/key/'timeline.csv').open() as f:
        rows = [{k: float(v) for k,v in row.items()} for row in csv.DictReader(f)]
    hz = int(key.split('-')[1])
    if len(rows) != 8*hz or rows[-1]['active'] or rows[-1]['peak']:
        raise ValueError(f'{key} incomplete or stuck')
    for i, row in enumerate(rows):
        if not (row['tick']==i+1 and 0<=row['active']<=32 and 0<=row['peak']<.95 and
                0<=row['underwater']<=1 and all(map(math.isfinite,row.values()))):
            raise ValueError((key, i))
    return rows


if __name__ == '__main__':
    a,b = map(Path,sys.argv[1:])
    for name in CASES:
        key = name+'-120-20'
        for i,(x,y) in enumerate(zip(load(a,key),load(b,key),strict=True)):
            for k,v in x.items():
                eps = .0001 if k in ('rms','peak') else 1e-8
                if not math.isclose(v,y[k],rel_tol=1e-8,abs_tol=eps):
                    raise ValueError((key,i,k,v,y[k]))
        print(key,'OK')
