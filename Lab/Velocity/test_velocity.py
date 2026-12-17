"""Fresh compact trial from a moving two-step pair. No archive required."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import mass, trip, validate_free, validate_initial


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)/'trial'
        for args in (['48','side','velocity','30'],['39','down','velocity','30'],
                     ['48','up','velocity','0'],['48','down','velocity'],
                     ['38','lattice','velocity','30','1']):
            assert subprocess.run([exe,base,*args]).returncode==2
            assert not list(Path(tmp).iterdir())
        for r in trip.radii:
            subprocess.run([exe,base,str(r),'lattice','velocity','30'],check=True)
            held = trip.read(base.with_suffix('.csv'))
            initial, = trip.read(base.with_suffix('.initial'))
            assert len(held)==2 and initial['frame']==1
            validate_initial(initial,held[-1])
            first = []
            for branch,count in [('check',1),('zero',2)]:
                file = Path(f'{base}-{branch}.csv')
                rows = trip.read(file)
                assert len(rows)==count
                validate_free(rows,'down',r,quick=True)
                steps = mass.read_steps(Path(str(file)+'.steps'))
                mass.check_steps(steps,trip.grams,rows[0],start=50.)
                first.append(steps[0]['water_Ns'])
            assert abs(first[0]-first[1])>1e-6


if __name__=='__main__':
    fresh(Path(sys.argv[1]).resolve())
