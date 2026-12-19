"""Check the real 3D dam-break output without the external MARIN archive."""
from pathlib import Path
import math
import subprocess
import sys
import tempfile

from SurfaceChecks import IMPACT, pulse_stats, series, wall_interval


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
        check(sys.argv[1], Path(directory))
