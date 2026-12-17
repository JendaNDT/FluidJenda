"""One-step sensitivity to the short-range particle pair correction (v47)."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
from zipfile import ZipFile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Gravity import series as gravity

build = repo/'build/pairing'
runs = build/'series'
archive = repo/'docs/protokoly/dvojice'
cases = gravity.cases
radii = gravity.velocity.trip.radii
buoyancy = 2.025*9.81
near = gravity.near


def probe(exe,state,output,*,off,quick=False,wall_density=True):
    args = [exe,state,output]
    if quick:
        args.append('lattice')
    if off:
        args.append('no-pairs')
    if not wall_density:
        args.append('no-wall-density')
    subprocess.run(args,check=True)
    rows = list(gravity.read(Path(str(output)+'.csv'),gravity.header+gravity.fields))
    cells = list(gravity.read(Path(str(output)+'-map.csv'),gravity.header+gravity.grid))
    gravity.verify(rows,cells)
    return rows,cells


def compare(rows,expected):
    if len(rows)!=len(expected):
        raise ValueError('Measurement count mismatch')
    for actual,control in zip(rows,expected):
        for k in control:
            near(actual[k],control[k])


def check_pair(on,off):
    # The first prediction precedes the pair constraint. At iteration 1
    # the density multiplier uses those same predicted positions.
    for i in (0,5):
        compare([off[0][i]],[on[0][i]])
        section = slice(i*225,(i+1)*225)
        compare(off[1][section],on[1][section])
        for side in ('bottom','top'):
            field = side+'_density_Ns'
            near(on[0][i+1][field],off[0][i+1][field])
        if off[0][i+4]['bottom_density_Ns']<=0:
            raise ValueError('Missing wall density support')


def checkpoints(states):
    initial,steps = gravity.velocity.load(gravity.velocity.archive)
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for d,r in cases:
            name = f'{d}-{r}.csv.state'
            if states.is_file():
                state = folder/name
                with ZipFile(states) as z:
                    member = z.getinfo('states/'+name)
                    if member.file_size>4000000:
                        raise ValueError('Oversized checkpoint')
                    state.write_bytes(z.read(member))
            else:
                state = states/name
            gravity.inspect_state(state,d,r,initial[d,r],steps[d,r,'keep'][0])
            yield d,r,state,folder


def collect(exe,states):
    baseline,tiles = gravity.audit(gravity.archive)
    runs.mkdir(parents=True,exist_ok=True)
    output = [[],[]]
    for d,r,state,folder in checkpoints(states):
        on = probe(exe,state,folder/'on',off=False)
        compare(on[0],baseline[d,r])
        compare(on[1],tiles[d,r])
        off = probe(exe,state,folder/'off',off=True)
        check_pair(on,off)
        for dest,table in zip(output,off):
            dest.extend([d,r/10,*row.values()] for row in table)
    for name,columns,values in zip(('impulses','contacts'),(gravity.fields,gravity.grid),output):
        gravity.write(runs/(name+'.csv'),['direction','radius_mm']+gravity.header+columns,values)


def differences(on,off):
    # Retain the sign, including any reversal. Compare absolute spreads
    # without dividing by the tiny differences of the prediction stage.
    for r in radii:
        for index,(g,i) in enumerate(gravity.keys):
            def delta(data,k):
                return 1000*(data['up',r][index][k]-data['down',r][index][k])
            a,b = delta(on,'water_Ns'),delta(off,'water_Ns')
            yield [r/10,g,i,a,b,abs(a)-abs(b),
                   *(delta(data,k) for k in gravity.components for data in (on,off))]


def forces(on,off):
    for d,r in cases:
        for index,g in ((4,1),(9,0)):
            a,b = [table[d,r][index]['water_Ns']*480 for table in (on,off)]
            yield [d,r/10,g,a,b,b-a]


def audit(folder):
    on = gravity.audit(gravity.archive)
    off = gravity.measurements(folder)
    for key in cases:
        pair = tuple(t[key] for t in off)
        gravity.verify(*pair)
        check_pair(tuple(t[key] for t in on),pair)
    labels = ['radius_mm','gravity','pass','net_on_mNs','net_off_mNs','spread_reduction_mNs']
    labels += [k.removesuffix('_Ns')+'_'+b+'_mNs' for k in gravity.components for b in ('on','off')]
    for name,columns,values in (
        ('difference',labels,list(differences(on[0],off[0]))),
        ('forces',['direction','radius_mm','gravity','on_N','off_N','change_N'],list(forces(on[0],off[0])))):
        if folder==runs:
            gravity.write(folder/(name+'.csv'),columns,values)
        gravity.check_table(folder,name,columns,values)
    print('8 on/off comparisons, 80 impulse balances and 36000 contact bins verified')
    return on,off


def compile_probe():
    core = build.parent/'core'
    subprocess.run(['cmake','-S',repo,'-B',core,'-DCMAKE_BUILD_TYPE=Release'],check=True)
    subprocess.run(['cmake','--build',core,'--target','GravityProbe','--config','Release'],check=True)
    return next(p/name for p in (core,core/'Release') for name in ('GravityProbe','GravityProbe.exe')
                if (p/name).is_file())


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--audit',action='store_true',help='check versioned measurements only')
    mode.add_argument('--states',type=Path,help='v46 or v47 data ZIP or directory of .csv.state files')
    parser.add_argument('--probe',type=Path,help='use a prebuilt GravityProbe')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        source = args.states or gravity.runs
        if not source.exists():
            parser.error('Supply --states Gravitace-data.zip or --states Dvojice-data.zip')
        collect(args.probe or compile_probe(),source)
        audit(runs)
