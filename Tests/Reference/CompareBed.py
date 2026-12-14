"""Validate FordRuns --bed against the original hydrograph, controls and route timers."""
import argparse
import csv
from pathlib import Path

from CompareFord import compare, read, summarize, transitions
from CompareGrids import check, write

COARSE, PARENT, FINE = ('native', .25), ('parent', .125), ('native', .125)
FIXED25, FIXED_PARENT, FIXED12 = ('fixed', .25), ('parent_fixed', .125), ('fixed', .125)
EXTENDED, WIDE = ('parent_extended', .125), ('parent_wide_fixed', .125)
CASES = {COARSE: (60, 32, 1), PARENT: (60, 32, 2), FINE: (60, 32, 1),
         EXTENDED: (92, 40, 1), FIXED25: (60, 32, 1), FIXED_PARENT: (60, 32, 1),
         FIXED12: (60, 32, 1), WIDE: (60, 32, 1)}


def verify(runs):
    with Path(__file__).with_name('FordTrace.csv').open(encoding='utf-8', newline='') as source:
        original = list(csv.DictReader(source))
    check(len(original) == 601, 'missing original measurements')
    for (name, dx, _), rows in runs.items():
        for t, (r, ref) in enumerate(zip(rows, original)):
            check(t == int(ref['tick']) and r['Q_m3_s'] == float(ref['Q_m3_s']), 'changed inflow')
            if name == 'native':
                old = float(ref[f'B_{int(1000*dx)}mm_m'])
                check(abs(old-r['B_m']) < 1e-9, f'original trace changed at tick {t}')
            if name.endswith('fixed'):
                check(r['steps'] == t*25, f'fixed step shortened at tick {t}')
            check(r['block_m'] >= 0 and (dx == .125 or r['block_m'] == r['B_m']), 'bad footprint')


def results(runs, case):
    name, dx = case
    rows = runs[name, dx, 1]
    result = summarize(runs, name, dx, CASES)
    del result['time_s']  # These runs isolate numerical effects, without benchmarking.
    result['bed_m'] = .25 if name.startswith('parent') else dx
    result['inlet_m'] = .25 if case == WIDE else dx
    result['fixed_ms'] = 4 if name.endswith('fixed') else ''
    for limit in (20, 30):
        result.update({'block_'+k: v for k, v in transitions(rows, limit, 'block_m').items()})
    return result


def generate(raw, out):
    runs = read(raw, CASES)
    verify(runs)
    summaries = [results(runs, case) for case in CASES]
    # The boundary check must preserve both timers. Other pairs intentionally
    # change one or more inputs and may legitimately disagree.
    pairs = [(PARENT, EXTENDED), (COARSE, FINE), (COARSE, PARENT), (PARENT, FINE),
             (FIXED25, FIXED12), (FIXED25, FIXED_PARENT), (FIXED_PARENT, FIXED12),
             (COARSE, FIXED25), (PARENT, FIXED_PARENT), (FINE, FIXED12),
             (FIXED_PARENT, WIDE), (FIXED25, WIDE)]
    comparisons = [compare(runs, *a, *b, boundary=b == EXTENDED) for a, b in pairs]
    # Reuse the two native adaptive traces from FordTrace.csv on the phone.
    curves = {'parent_m': PARENT, 'fixed250_m': FIXED25,
              'parent_fixed_m': FIXED_PARENT, 'fixed125_m': FIXED12}
    trace = [dict(tick=t, **{key: runs[name, dx, 1][t]['B_m']
                             for key, (name, dx) in curves.items()}) for t in range(601)]
    out.mkdir(exist_ok=True, parents=True)
    write(out/'BedSummary.csv', summaries)
    write(out/'BedComparison.csv', comparisons)
    write(out/'BedTrace.csv', trace)
    print(f'Verified {len(runs)} bed runs, 601 readings each. Wrote summaries and mobile traces.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('raw', type=Path)
    parser.add_argument('--out', type=Path, required=True)
    args = parser.parse_args()
    generate(args.raw, args.out)
