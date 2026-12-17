"""Fresh trajectories and analytical checks with no pre-existing checkpoints."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import gravity, pairing, fields, metrics, target, ticks, verify, close


def trial(gap,old,exe,folder):
    state = folder/'start.csv.state'
    output = folder/'out.csv'
    subprocess.run([gap,folder/'start','48','lattice','gravity','30'],check=True)
    reference,_ = pairing.probe(old,state,folder/'ref',off=False,quick=True)
    for args,code in (([],3),(['bad'],2),(['lattice','extra'],2)):
        assert subprocess.run([exe,state,output,*args]).returncode==code
    subprocess.run([exe,state,output,'lattice'],check=True)
    rows = list(gravity.read(output,fields))
    verify(rows,reference[4])
    for step in (0,ticks-1):
        assert len({row['water_N'] for row in rows[step::ticks]})==3
    assert all(row['total_ml']==13122 and row['rms_mm_s']>0 for row in rows)
    # Reject a damaged reference before starting any trajectory.
    lines = state.read_text().splitlines()
    lines[-1] = '0 0 0 0'
    state.write_text('\n'.join(lines)+'\n')
    assert subprocess.run([exe,state,output,'lattice']).returncode==5
    for field in ('time_ms','tick','percent','water_N','total_ml','bottom_density_N'):
        bad = [row.copy() for row in rows]
        bad[-1][field]+=1
        try:
            verify(bad,reference[4])
        except ValueError:
            continue
        raise AssertionError('Changed '+field+' accepted')


if __name__=='__main__':
    for actual,expected in zip(metrics([target-2,target+2]),(target,0,2,2,target-2,target+2)):
        close(actual,expected)
    with tempfile.TemporaryDirectory() as tmp:
        trial(*sys.argv[1:],Path(tmp))
