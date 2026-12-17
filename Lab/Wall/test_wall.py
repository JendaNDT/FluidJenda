"""Fresh solid-contact tests, without the archived releases."""
from pathlib import Path
import subprocess
import sys
import tempfile

from series import pairing, verify_pair


def trial(gap,exe,folder,r):
    state = folder/'start.csv.state'
    subprocess.run([gap,folder/'start',str(r),'lattice','gravity','30'],check=True)
    for flags in (['no-wall-density','no-wall-density'],['no-wall-density','unknown'],
                  ['no-pairs','no-pairs'],['no-wall-density','no-pairs','no-pairs']):
        assert subprocess.run([exe,state,folder/'bad','lattice',*flags]).returncode==2
        assert not (folder/'bad.csv').exists()
    for off in (False,True):
        def probe(density):
            return pairing.probe(exe,state,folder/'out',quick=True,off=off,wall_density=density)
        reference,variant = probe(True),probe(False)
        verify_pair(reference,variant)
        for n in (4,9):
            original = reference[0][n]
            actual = variant[0][n]
            assert actual['bottom_contact_Ns']+actual['top_contact_Ns']>0
            # Simply subtracting the recorded density impulse would not
            # change contact projections. The solve must actually be rerun.
            change = sum(abs(actual[k]-original[k]) for k in ('bottom_contact_Ns','top_contact_Ns'))
            assert change>1e-8
        for first,repeated in zip(reference,probe(True)):
            pairing.compare(first,repeated)
        try:
            verify_pair(reference,reference)
        except ValueError:
            pass
        else:
            raise AssertionError('Density contribution incorrectly accepted as zero')


if __name__=='__main__':
    with tempfile.TemporaryDirectory() as tmp:
        for radius in (38,48):
            trial(sys.argv[1],sys.argv[2],Path(tmp),radius)
