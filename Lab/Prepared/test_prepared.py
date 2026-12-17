"""Small lattice tests, including wrong coefficient and cross-version replay."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import calibration, gravity, levels, measure, prepare


def trial(gap,probe,folder):
    legacy = folder/'legacy'
    subprocess.run([gap,legacy,'48','lattice','gravity','30'],check=True)
    subprocess.run([probe,folder/'legacy.csv.state',folder/'control.csv','lattice'],check=True)
    control = list(gravity.read(folder/'control.csv',calibration.fields))
    states = []
    first = []
    for p in levels:
        base = folder/str(p)
        prepare(gap,base,'lattice',48,p)
        state = folder/f'{p}.csv.state'
        states.append(state.read_bytes())
        measure(probe,base,p,quick=True)
        rows = list(gravity.read(folder/f'{p}-force.csv',calibration.fields))
        assert len(rows)==calibration.ticks and all(row['percent']==p for row in rows)
        first.append(rows[0]['water_N'])
        switched = [row for row in control if row['percent']==p]
        if p==50:
            assert state.read_bytes()==(folder/'legacy.csv.state').read_bytes()
            assert rows==switched
        else:
            assert abs(first[-1]-switched[0]['water_N'])>1e-6
        wrong = '40' if p==50 else '50'
        assert subprocess.run([probe,state,folder/'bad','lattice',wrong]).returncode==5
    assert len(set(states))==len(set(first))==3
    for args in ([],['0'],['45'],['50','40'],['60x']):
        assert subprocess.run([gap,legacy,'48','lattice','prepared','30',*args]).returncode==2
        if args:
            assert subprocess.run([probe,state,folder/'bad','lattice',*args]).returncode==2


if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        trial(*sys.argv[1:],Path(tmp))
