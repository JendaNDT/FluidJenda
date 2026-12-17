"""One fixed step without the block's density support. Keep the solid projection."""
import argparse
from pathlib import Path
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Pairing import series as pairing

gravity = pairing.gravity
near = gravity.near
build = repo/'build/wall'
runs = build/'series'
archive = repo/'docs/protokoly/steny'
cases = pairing.cases
settings = ('pairs','no-pairs')


def verify_pair(control,trial):
    rows,cells = trial
    gravity.verify(rows,cells)
    for start in (0,5):
        # The first projection occurs before the density solve.
        pairing.compare([rows[start]],[control[0][start]])
        section = slice(start*225,(start+1)*225)
        pairing.compare(cells[section],control[1][section])
        for face in ('bottom','top'):
            if control[0][start+4][face+'_density_Ns']<=0:
                raise ValueError('Missing reference support')
        for row in rows[start:start+5]:
            for face in ('bottom','top'):
                near(row[face+'_density_Ns'],0)
                near(row[face+'_Ns'],row[face+'_contact_Ns'])


def collect(exe,states):
    references = pairing.audit(pairing.archive)
    output = {mode:([],[]) for mode in settings}
    for d,r,state,folder in pairing.checkpoints(states):
        for mode,reference in zip(settings,references):
            off = mode=='no-pairs'
            check = pairing.probe(exe,state,folder/'reference',off=off)
            for fresh,stored in zip(check,reference):
                pairing.compare(fresh,stored[d,r])
            trial = pairing.probe(exe,state,folder/'trial',off=off,wall_density=False)
            verify_pair(check,trial)
            for dest,table in zip(output[mode],trial):
                dest.extend([d,r/10,*row.values()] for row in table)
    for mode,tables in output.items():
        dest = runs/mode
        dest.mkdir(parents=True,exist_ok=True)
        for name,columns,values in zip(('impulses','contacts'),(gravity.fields,gravity.grid),tables):
            gravity.write(dest/(name+'.csv'),['direction','radius_mm']+gravity.header+columns,values)


def effects(branches):
    for mode,(control,trial) in branches.items():
        for d,r in cases:
            for n,(g,i) in enumerate(gravity.keys):
                a,b = [t[0][d,r][n] for t in (control,trial)]
                def vertical(row,component):
                    return (row['bottom_'+component+'_Ns']-row['top_'+component+'_Ns'])*1000
                density = vertical(a,'density')
                contact = [vertical(row,'contact') for row in (a,b)]
                on,off = [row['water_Ns']*1000 for row in (a,b)]
                change = contact[1]-contact[0]
                near(off-on,change-density)
                yield [d,r/10,g,int(mode=='pairs'),i,on,off,off-on,density,*contact,change]


def summary(branches):
    # Compare arrival spreads at fixed gravity and pair strength. A reference
    # to hydrostatic buoyancy only makes sense in the normal-gravity branch.
    for mode,(control,trial) in branches.items():
        for index,g in ((4,1),(9,0)):
            for r in pairing.radii:
                for wall,group in ((1,control),(0,trial)):
                    a,b = [group[0][d,r][index]['water_Ns']*480 for d in ('down','up')]
                    yield [r/10,g,int(mode=='pairs'),wall,a,b,b-a,abs(b-a)]


def audit(folder):
    branches = {}
    for mode,control in zip(settings,pairing.audit(pairing.archive)):
        trial = gravity.measurements(folder/mode)
        for key in cases:
            verify_pair(tuple(t[key] for t in control),tuple(t[key] for t in trial))
        branches[mode] = control,trial
    for name,columns,rows in [
        ('effects','direction radius_mm gravity pairs pass on_mNs off_mNs change_mNs '
         'density_on_mNs contact_on_mNs contact_off_mNs contact_change_mNs',effects),
        ('forces','radius_mm gravity pairs wall_density from_above_N from_below_N '
         'below_minus_above_N spread_N',summary)]:
        values = list(rows(branches))
        labels = columns.split()
        if folder==runs:
            gravity.write(folder/(name+'.csv'),labels,values)
        gravity.check_table(folder,name,labels,values)
    print('16 matched comparisons, 160 balances, 72000 vertical contact bins verified')
    return branches


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--audit',action='store_true',help='check versioned measurements only')
    mode.add_argument('--states',type=Path,help='data ZIP from v46, v47 or v48, or a directory of states')
    parser.add_argument('--probe',type=Path,help='use a prebuilt GravityProbe')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        source = args.states or gravity.runs
        if not source.exists():
            parser.error('Supply --states Steny-data.zip or a directory of checkpoints')
        collect(args.probe or pairing.compile_probe(),source)
        audit(runs)
