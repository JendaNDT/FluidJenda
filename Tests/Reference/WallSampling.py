"""Check the real 3D dam-break output without the external MARIN archive."""
from pathlib import Path
import math
import subprocess
import sys
import tempfile

from SurfaceChecks import IMPACT, pulse_stats, series, wall_interval


def compare_clock(slow, fast):
    """Všechny společné stavy, integrály a špičky při poměru výstupů 1 : 10."""
    if len(fast) != 10*(len(slow)-1)+1 or slow[0] != fast[0]:
        raise ValueError('Nesouhlasí počátek nebo délka záznamu')
    largest = 0.
    for i, row in enumerate(slow[1:], 1):
        samples = fast[10*i-9:10*i+1]
        if any(len(s) != len(row) for s in samples):
            raise ValueError('Odlišný počet veličin')
        for k, value in enumerate(row):
            if k in (8, 9, 16, 17, 18, 19, 20, 21, 27):
                other = math.fsum(s[k] for s in samples)
                largest = max(largest, abs(value-other))
                equal = math.isclose(value, other, rel_tol=1e-11, abs_tol=1e-10)
            else:
                other = max(s[k] for s in samples) if k in (10, 11) else samples[-1][k]
                equal = value == other
            if not equal:
                raise ValueError(f'Jiné časování v {row[0]} s, sloupec {k}: {value} / {other}')
    return largest


def schedule(log):
    steps = [line for line in log.splitlines() if line.startswith('steps=')]
    if len(steps) != 1:
        raise ValueError('Chybí jednoznačný protokol výpočtu')
    return steps[0]


def compare_sections(slow, fast):
    """Kontrola řezu nad hranou a všech čtyř sond včetně okamžiku smáčení."""
    def trace(log):
        return [list(map(float, s[4:].split(','))) for s in log.splitlines() if s.startswith('rez,')]
    a, b = trace(slow), trace(fast)
    if not a or len(b) != 10*(len(a)-1)+1 or a[0] != b[0] or any(len(r) != 19 for r in a+b):
        raise ValueError('Neshoda délky nebo formátu řezu')
    for i, row in enumerate(a[1:], 1):
        for k, value in enumerate(row):
            if k in (11, 13, 15, 17):
                equal = math.isclose(value, math.fsum(s[k] for s in b[10*i-9:10*i+1]),
                                     rel_tol=1e-10, abs_tol=1e-10)
            else:
                equal = value == b[i*10][k]
            if not equal:
                raise ValueError(f'Jiný řez v {row[0]} s, sloupec {k}')


def check_clock(executable, root, contact=False, momentum=False):
    # Krátký krok i krok delší než záznam. Proud už musí dopadnout na horní plochu.
    for hz in (500, 2000):
        runs, logs = [], []
        for mode in ('marin', 'sensor'):
            path = root/f'{mode}-16-{hz}.csv'
            with path.open('wb') as out:
                run = subprocess.run([executable, mode, '16', str(hz), '145', '--spray', '--cut',
                                      '--deposit', '--plume', '--flight', '--compact', '--reservoir',
                                      '--capture', '--isolated', '--track'] + (['--contact'] if contact else [])
                                     + (['--momentum'] if momentum else []),
                                     stdout=out, stderr=subprocess.PIPE, check=True)
            logs.append(run.stderr.decode('utf-8'))
            if ('momentum=1' in logs[-1].split()) != momentum:
                raise ValueError('Nesouhlasí režim přenosu hybnosti')
            runs.append(series(path, 1.45))
        if schedule(logs[0]) != schedule(logs[1]) or not any(abs(r[9]) > 1e-6 for r in runs[0]):
            raise ValueError(f'Neshoda postupu výpočtu nebo chybějící impuls při {hz} Hz')
        compare_clock(*runs)
        compare_sections(*logs)
        if contact and (any(s[21] for s in runs[1]) or not any(s[15] > 0. for s in runs[1])):
            raise ValueError('Chybí kontakt nebo je započtená reakce přes suchou plochu')


def check(executable, root):
    # A pulse entirely inside the second bin. The 10 ms records store
    # its integral even when both endpoint pressure samples are zero.
    raw = [[0.,0.],[.01,0.],[.015,400.],[.02,0.]]
    saved = [[t]+[0.]*17 for t in (0.,.01,.02)]
    saved[2][8] = 2.
    for peak,half in (pulse_stats(raw,1,0.,.02,True), pulse_stats(saved,3,0.,.02)):
        if not math.isclose(peak,200.) or half!=.02:
            raise ValueError('Incorrect pulse integration or timing')
    if pulse_stats(saved,4,0.,.02)!=(0.,None):
        raise ValueError('A dry probe has no impact time')
    measurements = []
    for mode in ('marin', 'sensor'):
        path = root / f'{mode}-10-1000.csv'
        with path.open('wb') as out:
            subprocess.run([executable, mode, '10', '1000', '200'], stdout=out, check=True)
        data = series(path, 2)
        for previous, row in zip(data, data[1:]):
            if len(row) != 24 or abs(row[5] - data[0][5]) > 1e-8:
                raise ValueError(f'Bad balance or format at {row[0]}')
            if not (row[22]>=previous[22]>=0 and row[23]>=previous[23]>=0):
                raise ValueError('Air diagnostics must be running maxima')
            for i in (0, 1):
                if not 0 <= row[14+i] <= 1+1e-12:
                    raise ValueError('Unbounded contact area')
                if row[3+i] > row[10+i] or row[8+i] > (row[0]-previous[0])*row[10+i]+1e-9:
                    raise ValueError('Substep peak cannot be below the last or average pressure')
        measurements.append([wall_interval(data,k,lo,hi)
                             for k,(lo,hi) in enumerate(IMPACT.values(),3)])
    # Same 1 ms integration, tenfold difference in reporting cadence.
    # This is an invariance test, not a physical validation at 10 cm.
    for slow,fast in zip(*measurements):
        if not (slow[0]>0 and slow[1]>0 and all(
                math.isclose(x,y,rel_tol=1e-5,abs_tol=1e-8) for x,y in zip(slow,fast))):
            raise ValueError(f'Sampling dependence: {slow} vs {fast}')


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as directory:
        if sys.argv[2:] in (['--clock'], ['--clock', '--contact'], ['--clock', '--contact', '--momentum']):
            check_clock(sys.argv[1], Path(directory), '--contact' in sys.argv[2:], '--momentum' in sys.argv[2:])
        else:
            check(sys.argv[1], Path(directory))
