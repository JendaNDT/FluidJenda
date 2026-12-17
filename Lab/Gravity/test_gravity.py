"""Small end-to-end trials with no local archives or previous simulations."""
from pathlib import Path
import subprocess
import sys
import tempfile

import series


def trial(gap,probe,folder,r):
    base = folder/'pilot'
    state = folder/'pilot.csv.state'
    output = folder/'out'
    subprocess.run([gap,base,str(r),'lattice','gravity','30'],check=True)
    subprocess.run([probe,state,output,'lattice'],check=True)
    rows = list(series.read(folder/'out.csv',series.header+series.fields))
    cells = list(series.read(folder/'out-map.csv',series.header+series.grid))
    series.verify(rows,cells)
    # The unrestricted first substep sees the same block position.
    subprocess.run([gap,base,str(r),'lattice','velocity','30'],check=True)
    first = series.velocity.mass.read_steps(folder/'pilot-zero.csv.steps')[0]
    for k in ('bottom_Ns','top_Ns','water_Ns'):
        series.near(rows[4][k],first[k])
    assert abs(rows[4]['water_Ns']-rows[9]['water_Ns'])>1e-6
    assert rows[9]['bottom_Ns']>0
    cells[-1]['bottom_Ns']+=.001
    try:
        series.verify(rows,cells)
    except ValueError:
        pass
    else:
        raise AssertionError('Changed contact map accepted')
    assert subprocess.run([probe,state,output]).returncode==3
    lines = state.read_text().splitlines()
    for broken,code in [(lines[:-1],3),(lines+['0'],3),(lines[:-1]+['0 0 0 0'],5)]:
        state.write_text('\n'.join(broken)+'\n')
        assert subprocess.run([probe,state,output,'lattice']).returncode==code


if __name__=='__main__':
    gap,probe = map(Path,sys.argv[1:])
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for args in (['48','side','gravity','30'],['39','down','gravity','30'],
                     ['48','up','gravity','0'],['48','down','gravity'],
                     ['38','lattice','gravity','30','1']):
            assert subprocess.run([gap,folder/'invalid',*args]).returncode==2
        assert not list(folder.iterdir())
        for r in (38,48):
            trial(gap,probe,folder,r)
