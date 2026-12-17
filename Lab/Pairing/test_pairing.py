"""Fresh matched interventions on short checkpoints, independent of the archives."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import check_pair, compare, probe


def trial(gap,exe,folder,r):
    state = folder/'start.csv.state'
    subprocess.run([gap,folder/'start',str(r),'lattice','gravity','30'],check=True)
    for args in (['no-pairs'],['lattice','typo'],['lattice','no-pairs','extra']):
        assert subprocess.run([exe,state,folder/'bad',*args]).returncode!=0
    assert not (folder/'bad.csv').exists()
    on = probe(exe,state,folder/'on',off=False,quick=True)
    off = probe(exe,state,folder/'off',off=True,quick=True)
    check_pair(on,off)
    for i in (4,9):
        assert abs(off[0][i]['water_Ns']-on[0][i]['water_Ns'])>1e-8
        assert off[0][i]['bottom_contact_Ns']>0
    again = probe(exe,state,folder/'again',off=False,quick=True)
    for original,repeated in zip(on,again):
        compare(original,repeated)
    off[0][1]['bottom_density_Ns']+=.00001
    try:
        check_pair(on,off)
    except ValueError:
        pass
    else:
        raise AssertionError('Changed first density contribution accepted')


if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        for radius in (38,48):
            trial(sys.argv[1],sys.argv[2],Path(tmp),radius)
