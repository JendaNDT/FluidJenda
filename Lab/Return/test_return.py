"""Path symmetry, phase boundaries and short C++ trajectory checks."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

from series import (directions, radii, leg, back, release, weight, gap, mass, prescribed,
                    read, validate)


class PathTest(unittest.TestCase):
    def test_round_trip(self):
        for i in range(release+1):
            self.assertEqual(prescribed(i,0),(47.5,0.))
            high,v = prescribed(i,1)
            low,w = prescribed(i,-1)
            self.assertAlmostEqual(high+low,95.)
            self.assertAlmostEqual(v,-w)
            if i>=back:
                self.assertEqual((high,v),(47.5,0.))
        self.assertEqual(prescribed(leg,1),(50.,0.))
        self.assertEqual(prescribed(leg,-1),(45.,0.))
        self.assertEqual(prescribed(leg/2,1),(48.75,25.))
        self.assertEqual(prescribed(leg*1.5,1),(48.75,-25.))
        self.assertEqual(release-back,300)

    def test_neutral(self):
        self.assertAlmostEqual(gap.buoyancy,weight)
        self.assertEqual(release,318)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)/'trial'
        for args in (['48','side','return','30'],['39','down','return','30'],
                     ['48','down','return','0'],['48','down','return'],
                     ['38','lattice','return','30','1']):
            assert subprocess.run([exe,base,*args]).returncode==2
            assert not list(Path(tmp).iterdir())
        for r in radii:
            prefix = Path(tmp)/str(r)
            subprocess.run([exe,prefix,str(r),'lattice','return','30'],check=True)
            traces = {}
            for p in directions:
                path = Path(f'{prefix}-{p}.csv')
                rows = read(path)
                assert len(rows)==6
                validate(rows,r,p,quick=True)
                steps = mass.read_steps(Path(str(path)+'.steps'))
                mass.check_steps(steps,2025,rows[-1],start=50.)
                traces[p] = rows
                assert Path(str(path)+'.bin').read_bytes().count(b'\xff\xff')==6
            assert [traces[p][1]['gap_mm'] for p in directions]==[50.,52.5,47.5]
            assert {rows[4]['gap_mm'] for rows in traces.values()}=={50.}
            assert len({rows[5]['water_N'] for rows in traces.values()})==3


if __name__=='__main__':
    if len(sys.argv)==3 and sys.argv[1]=='--fresh':
        fresh(Path(sys.argv[2]).resolve())
    else:
        unittest.main()
