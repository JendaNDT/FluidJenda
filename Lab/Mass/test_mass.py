"""Impulse tests and a short run of the same three C++ branches."""
import csv
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from series import gap, masses, check_steps, check_first, read_steps


def hydrostatic(grams):
    """One free frame under steady Archimedean buoyancy."""
    duration = 1/480
    a = 1000*(gap.buoyancy/(grams/1000)-9.81)
    rows = []
    for i in range(1,9):
        rows.append(dict(step=i,dt_s=duration,gap_mm=47.5+a*duration**2*(i-1)*i/2,
                         bottom_Ns=27*duration,top_Ns=(27-gap.buoyancy)*duration,
                         water_Ns=gap.buoyancy*duration,velocity_mm_s=a*duration*i))
    frame = dict(gap_mm=rows[-1]['gap_mm'],velocity_mm_s=a/60,
                 bottom_N=27,top_N=27-gap.buoyancy,water_N=gap.buoyancy)
    return rows,frame


class BalanceTest(unittest.TestCase):
    def test_equal_buoyancy(self):
        triple = {}
        for grams in masses:
            steps,frame = hydrostatic(grams)
            check_steps(steps,grams,frame)
            triple[grams] = steps
        check_first(triple)
        self.assertGreater(triple[1694][-1]['gap_mm'],47.5)
        self.assertAlmostEqual(triple[2025][-1]['gap_mm'],47.5)
        self.assertLess(triple[2356][-1]['gap_mm'],47.5)

    def test_corruption(self):
        steps,frame = hydrostatic(2025)
        with self.assertRaises(ValueError):
            check_steps(steps,1694,frame)
        with self.assertRaises(AssertionError):
            check_steps(steps[:-1],2025,frame)
        steps[2]['gap_mm'] += .01
        with self.assertRaises(ValueError):
            check_steps(steps,2025,frame)
        triple = {g: hydrostatic(g)[0] for g in masses}
        triple[1694][0]['water_Ns'] += .001
        with self.assertRaises(ValueError):
            check_first(triple)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)/'trial'
        for args in (['48','lattice','mass','30'],['48','lattice','mass','30','2'],
                     ['48','down','mass','0'],['48','up','mass','30','601'],
                     ['38','up','mass','30','0'],['39','down','mass','30'],
                     ['48','side','mass','30'],['48','down','mass','30','2s']):
            assert subprocess.run([exe,base,*args]).returncode == 2
            assert not list(Path(tmp).iterdir())
        for radius in (48,38):
            triple = {}
            prefix = Path(tmp)/str(radius)
            subprocess.run([exe,prefix,str(radius),'lattice','mass','30','1'],check=True)
            for g in masses:
                path = Path(f'{prefix}-{g}.csv')
                with path.open(encoding='ascii') as f:
                    [frame] = [{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]
                assert frame['total_ml']==13122 and frame['steps']==8 and frame['retries']==0
                triple[g] = read_steps(Path(str(path)+'.steps'))
                check_steps(triple[g],g,frame,start=50)
            check_first(triple)


if __name__ == '__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--fresh':
        fresh(Path(sys.argv[2]).resolve())
    else:
        unittest.main()
