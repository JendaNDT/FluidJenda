"""One fixed 1/480 s step from each v45 release, gravity on and off."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
from pathlib import Path
import math
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Velocity import series as velocity

build = repo/'build/gravity'
runs = build/'series'
archive = repo/'docs/protokoly/gravitace'
cases = velocity.cases
header = ['gravity','pass']
components = ['bottom_contact_Ns','bottom_density_Ns','top_contact_Ns','top_density_Ns']
fields = components+['bottom_Ns','top_Ns','water_Ns']
grid = ['x','y','bottom_Ns','top_Ns']
keys = [(g,i) for g in (1,0) for i in range(5)]
indices = [(x,y) for y in range(15) for x in range(15)]


def near(x,y):
    if not abs(x-y)<1e-11:
        raise ValueError(f'{x} != {y}')


def read(path, columns):
    with path.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        if reader.fieldnames != columns:
            raise ValueError(f'Unexpected header in {path}')
        for row in reader:
            if None in row:
                raise ValueError(f'Extra column in {path}')
            row = {k:v if k=='direction' else float(v) for k,v in row.items()}
            if any(not math.isfinite(v) for k,v in row.items() if k!='direction'):
                raise ValueError(f'Non-finite measurement in {path}')
            for k in ('pass','gravity','x','y'):
                if k in row:
                    if not row[k].is_integer():
                        raise ValueError(f'Non-integer {k} in {path}')
                    row[k] = int(row[k])
            yield row


def write(path, columns, rows):
    with path.open('w',encoding='ascii',newline='') as f:
        writer = csv.writer(f,lineterminator='\n')
        writer.writerow(columns)
        writer.writerows(rows)


def verify(rows, cells, control=None):
    if len(rows)!=10 or len(cells)!=2250:
        raise ValueError('Expected two predictions, eight passes and ten 15x15 maps')
    previous = {}
    for n,(g,i) in enumerate(keys):
        row = rows[n]
        tiles = cells[225*n:225*(n+1)]
        if (row['gravity'],row['pass'])!=(g,i):
            raise ValueError('Gravity or iteration mismatch')
        for (x,y),tile in zip(indices,tiles):
            if (tile['gravity'],tile['pass'],tile['x'],tile['y'])!=(g,i,x,y):
                raise ValueError('Invalid map coordinates')
            for k in ('bottom_Ns','top_Ns'):
                if tile[k]<0 or (i and tile[k]<previous[x,y,k]):
                    raise ValueError('Invalid cumulative contact')
                previous[x,y,k] = tile[k]
        for face in ('bottom','top'):
            total = row[face+'_Ns']
            contact = row[face+'_contact_Ns']
            density = row[face+'_density_Ns']
            near(contact+density,total)
            near(math.fsum(t[face+'_Ns'] for t in tiles),contact)
            if density < -1e-12 or (i and density < rows[n-1][face+'_density_Ns']-1e-12):
                raise ValueError('Invalid cumulative density contribution')
            if not i:
                near(density,0)
                if not g or face=='bottom':
                    near(contact,0)
        near(row['bottom_Ns']-row['top_Ns'],row['water_Ns'])
        if control and g and i==4:
            near(control['dt_s'],1/480)
            near(control['gap_mm'],47.5)
            for k in fields[-3:]:
                near(row[k],control[k])


def inspect_state(path,d,r,initial,keep):
    with path.open(encoding='ascii') as f:
        radius,stage,gap,time = map(float,next(f).split())
        near(radius,r)
        near(stage,4 if d=='down' else 10)
        near(gap*1000,initial['gap_mm'])
        near(time,initial['time_s'])
        samples = [list(map(float,next(f).split())) for _ in range(13122)]
        net,_,bottom,_ = map(float,next(f).split())
        near(net,keep['water_Ns'])
        near(bottom,keep['bottom_Ns'])
    speeds = [sum(v*v for v in sample[3:]) for sample in samples]
    near(math.sqrt(sum(speeds)/len(samples))*1000,initial['rms_mm_s'])
    near(math.sqrt(max(speeds))*1000,initial['peak_mm_s'])
    for j,k in enumerate(('px_Ns','py_Ns','pz_Ns'),3):
        near(sum(p[j] for p in samples)*.001,initial[k])


def verify_prefix(d,r):
    # Compare every frame up to the snapshot against the archived approach
    # and the subsequent hold. The v45 free path starts after this prefix.
    trip = velocity.trip
    base = velocity.sink.release(d)
    source = velocity.sink.archive/velocity.sink.filename(d,r)
    held = (trip.archive if d=='down' else velocity.arrival.archive)/f'{r}-still.csv'
    reference = trip.read(source)[:base+1]+trip.read(held)[:trip.release]
    velocity.mass.check_prefix(runs/f'{d}-{r}.csv',reference,0,velocity.release(d)+1,list(reference[0]))


def collect(exe,folder):
    initial,steps = velocity.load(velocity.archive)
    all_rows,all_cells = [],[]
    for d,r in cases:
        name = f'{d}-{r}'
        state = folder/(name+'.csv.state')
        if folder==runs:
            verify_prefix(d,r)
        inspect_state(state,d,r,initial[d,r],steps[d,r,'keep'][0])
        base = runs/(name+'-impulses')
        subprocess.run([exe,state,base],check=True)
        for dest,suffix,labels in ((all_rows,'.csv',fields),(all_cells,'-map.csv',grid)):
            for row in read(Path(str(base)+suffix),header+labels):
                dest.append([d,r/10,*row.values()])
    for name,labels,data in [('impulses',fields,all_rows),('contacts',grid,all_cells)]:
        write(runs/(name+'.csv'),['direction','radius_mm']+header+labels,data)


def measurements(folder):
    def grouped(name,labels):
        data = {key:[] for key in cases}
        for row in read(folder/(name+'.csv'),['direction','radius_mm']+header+labels):
            key = row.pop('direction'),row.pop('radius_mm')*10
            data[key].append(row)
        return data
    return grouped('impulses',fields), grouped('contacts',grid)


def audit(folder):
    _,steps = velocity.load(velocity.archive)
    impulses,cells = measurements(folder)
    for d,r in cases:
        verify(impulses[d,r],cells[d,r],steps[d,r,'zero'][0])
    # Magnitudes on the two faces are positive. Net impulse is signed.
    comparison = []
    for r in velocity.trip.radii:
        for index,g in ((4,1),(9,0)):
            diff = [1000*(impulses['up',r][index][k]-impulses['down',r][index][k]) for k in fields]
            comparison.append([r/10,g,*diff])
    labels = ['radius_mm','gravity']+['delta_'+k.replace('_Ns','_mNs') for k in fields]
    check_table(folder,'difference',labels,comparison)
    zones = []
    for d,r in cases:
        for index,g in ((4,1),(9,0)):
            values = cells[d,r][index*225:(index+1)*225]
            for edge in (0,1):
                group = [t for t in values if (min(t['x'],14-t['x'],t['y'],14-t['y'])==0)==edge]
                totals = [1000*math.fsum(t[k] for t in group) for k in ('bottom_Ns','top_Ns')]
                zones.append([d,r/10,g,edge,len(group),*totals])
    check_table(folder,'regions',['direction','radius_mm','gravity','edge','tiles',
                                  'bottom_contact_mNs','top_contact_mNs'],zones)
    print('4 releases, 8 branches, 40 impulse balances, 18000 contact bins verified')
    return impulses,cells


def check_table(folder,name,labels,values):
    path = folder/(name+'.csv')
    if folder==runs:
        write(path,labels,values)
    stored = list(read(path,labels))
    if len(stored)!=len(values):
        raise ValueError(f'Incomplete {name} table')
    for row,expected in zip(stored,values):
        for k,value in zip(labels,expected):
            if k=='direction':
                if row[k]!=value:
                    raise ValueError('Direction mismatch')
            else:
                near(row[k],value)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check',action='store_true',help='reuse local trajectories and checkpoints')
    mode.add_argument('--states',type=Path,help='directory of four downloaded .csv.state files')
    mode.add_argument('--audit',action='store_true',help='audit the committed CSVs only')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
        return
    runs.mkdir(parents=True,exist_ok=True)
    gap = velocity.trip.gap.compile_probe()
    subprocess.run(['cmake','--build',repo/'build/core','--target','GravityProbe','--config','Release'],check=True)
    if not args.check and not args.states:
        def run(d):
            for r in velocity.trip.radii:
                subprocess.run([gap,runs/f'{d}-{r}',str(r),d,'gravity','30'],check=True)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run,velocity.arrival.approaches))
    collect(gap.with_name('GravityProbe'+gap.suffix),args.states or runs)
    audit(runs)


if __name__=='__main__':
    main()
