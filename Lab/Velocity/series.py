"""One-time particle velocity reset at release, paired with the v43/v44 controls."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import math
from pathlib import Path
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Arrival import series as arrival

trip = arrival.trip
mass, sink, near = trip.mass, trip.sink, trip.gap.near
build = repo/'build/velocity'
runs = build/'series'
archive = repo/'docs/protokoly/rychlosti'
cases = [(d,r) for r in trip.radii for d in arrival.approaches]
branches = ('keep','zero')
hz, end = trip.hz, trip.free
initial_fields = 'frame time_s count gap_mm rms_mm_s peak_mm_s px_Ns py_Ns pz_Ns energy_J residual_mm_s'.split()


def release(d):
    return sink.release(d)+trip.release


def filename(d,r,kind):
    return f'{d}-{r}-{kind}.csv'


def control_folder(d):
    return trip.runs if d=='down' else arrival.runs


def validate_initial(row,held):
    assert all(math.isfinite(x) for x in row.values())
    assert row['frame']==held['frame'] and row['count']==held['total_ml']==13122
    near(row['time_s'],row['frame']/hz,1e-10)
    near(row['gap_mm'],held['gap_mm'])
    near(row['rms_mm_s'],held['rms_mm_s'],1e-8)
    assert 0<row['rms_mm_s']<=row['peak_mm_s'] and row['residual_mm_s']==0
    kg = row['count']*.001
    near(row['energy_J'],.5*kg*(row['rms_mm_s']*.001)**2,1e-14)
    momentum2 = sum(row[k]**2 for k in ('px_Ns','py_Ns','pz_Ns'))
    assert momentum2<=2*kg*row['energy_J']+1e-15


def validate_free(rows,d,r,*,quick=False):
    first = 2 if quick else release(d)+1
    trip.depth.initial.check_spacing(rows,9,first_frame=first)
    v = 0.
    for i,row in enumerate(rows,first):
        assert all(math.isfinite(x) for x in row.values())
        assert row['frame']==i and row['stage']==(0 if quick else sink.hold.stages[d])
        trip.gap.check_frame(row,3)
        sink.hold.check_layer(row,r)
        trip.depth.check_cover(row,30)
        v += (row['water_N']-trip.weight)*1000/(trip.grams/1000*hz)
        near(row['velocity_mm_s'],v)


def check_prefix(folder,d,r,old):
    # The complete hold consists of the common v41 prefix and the 318
    # prescribed frames before the first free frame in v43 or v44.
    base = sink.release(d)
    source = sink.archive/sink.filename(d,r)
    with source.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        columns = reader.fieldnames
        prefix = [{k:float(v) for k,v in row.items()} for row in reader][:base+1]
    expected = prefix+old[1:trip.release+1]
    mass.check_prefix(folder/f'{d}-{r}.csv',expected,0,release(d)+1,columns)
    mass.check_prefix(folder/filename(d,r,'check'),old,trip.release+1,1,columns)


def collect(folder):
    """Retain the original precision of the initial state and both eight-step traces."""
    for name in ('initial','steps'):
        is_step = name=='steps'
        fields = ['direction','radius_mm']+(['branch',*mass.steps_header] if is_step else initial_fields)
        with (folder/(name+'.csv')).open('w',encoding='ascii',newline='') as f:
            writer = csv.writer(f,lineterminator='\n')
            writer.writerow(fields)
            for d,r in cases:
                if is_step:
                    for b,kind in [('keep','check'),('zero','zero')]:
                        for step in mass.read_steps(folder/(filename(d,r,kind)+'.steps')):
                            writer.writerow([d,r/10,b,*(step[k] for k in mass.steps_header)])
                else:
                    values, = trip.read(folder/f'{d}-{r}.initial')
                    writer.writerow([d,r/10,*(values[k] for k in initial_fields)])


def load(folder):
    initial = {}
    steps = {(d,r,b):[] for d,r in cases for b in branches}
    for name in ('initial','steps'):
        with (folder/(name+'.csv')).open(encoding='ascii') as f:
            reader = csv.DictReader(f)
            fields = mass.steps_header if name=='steps' else initial_fields
            assert reader.fieldnames==['direction','radius_mm']+(['branch'] if name=='steps' else [])+fields
            for row in reader:
                key = row['direction'],float(row['radius_mm'])*10
                values = {k:float(row[k]) for k in fields}
                if name=='steps':
                    steps[key+(row['branch'],)].append(values)
                else:
                    assert key not in initial
                    initial[key] = values
    assert set(initial)==set(cases)
    return initial,steps


def measures(rows,steps):
    first = steps[0]
    yield 'first_water_mNs',first['water_Ns']*1000
    yield 'first_net_mNs',(first['water_Ns']-trip.weight*first['dt_s'])*1000
    yield 'first_velocity_mm_s',first['velocity_mm_s']
    yield 'frame1_velocity_mm_s',rows[1]['velocity_mm_s']
    yield 'frame1_rms_mm_s',rows[1]['rms_mm_s']
    for i in (1,6,15,30,*range(hz,end+1,hz)):
        yield f'shift_frame_{i}_mm',rows[i]['shift_mm']
    yield 'last_second_mm',rows[-1]['gap_mm']-rows[-1-hz]['gap_mm']
    yield 'travel_mm',sink.motion(rows,0,end)[1]


def overview(data,steps):
    rows = []
    for d,r in cases:
        a,b = [dict(measures(data[d,r,k],steps[d,r,k])) for k in branches]
        for field in a:
            rows.append([d,r/10,field,a[field],b[field],b[field]-a[field]])
        diff = [y['gap_mm']-x['gap_mm'] for x,y in zip(data[d,r,'keep'],data[d,r,'zero'])]
        peak = max(range(1,end+1),key=lambda i:abs(diff[i]))
        x,y = (data[d,r,k][peak]['shift_mm'] for k in branches)
        rows.append([d,r/10,f'peak_difference_frame_{peak}_mm',x,y,diff[peak]])
    return sink.table(['direction','radius_mm','metric','keep','zero','zero_minus_keep'],rows)


def history(data):
    rows = []
    for r in trip.radii:
        for i in range(end+1):
            a,b = [data['up',r,k][i]['shift_mm']-data['down',r,k][i]['shift_mm'] for k in branches]
            rows.append([r/10,i,i/hz,a,b,b-a])
    return sink.table(['radius_mm','frame','time_s','keep_below_minus_above_mm',
                       'zero_below_minus_above_mm','change_mm'],rows)


def windows(data):
    fields = 'bottom_N top_N water_N density_N contact_N rms_mm_s layer_mm_s'.split()
    output = []
    for (d,r,b),rows in data.items():
        for lo,hi in [(0,1),(0,12),(0,120),(0,end),*((i,i+hz) for i in range(0,end,hz))]:
            avg = [trip.mean(rows,k,lo,hi) for k in fields]
            force = avg[2]-trip.weight
            dv = rows[hi]['velocity_mm_s']-rows[lo]['velocity_mm_s']
            near(force*(hi-lo)/hz,trip.grams*dv/1e6,1e-8)
            output.append([d,r/10,b,lo/hz,hi/hz,rows[hi]['shift_mm']-rows[lo]['shift_mm'],*avg,force])
    return sink.table(['direction','radius_mm','branch','from_s','to_s','change_mm',*fields,'net_N'],output)


def audit(folder):
    frozen = folder==archive
    groups = arrival.audit(arrival.archive)
    if not frozen:
        collect(folder)
    initial,steps = load(folder)
    data = {}
    for d,r in cases:
        controls,previous = groups[d]
        old = controls[r,'still']
        if not frozen:
            check_prefix(folder,d,r,old)
        keep = old[trip.release:]
        held = keep[0]
        validate_initial(initial[d,r],held)
        for actual,expected in zip(steps[d,r,'keep'],previous[r,'still']):
            for k in mass.steps_header:
                near(actual[k],expected[k],1e-10)
        rows = trip.read(folder/filename(d,r,'zero'))
        assert len(rows)==end
        validate_free(rows,d,r)
        # At time zero positions and the last held forces are unchanged.
        reset = dict(held,rms_mm_s=0.,layer_mm_s=0.,vertical_mm_s=0.,outward_mm_s=0.)
        data[d,r,'keep'] = keep
        data[d,r,'zero'] = [reset,*rows]
        for b in branches:
            mass.check_steps(steps[d,r,b],trip.grams,data[d,r,b][1])
    for name,text in [('overview',overview(data,steps)),('history',history(data)),('windows',windows(data))]:
        dest = folder/(name+'.csv')
        if frozen:
            assert dest.read_text(encoding='ascii')==text, dest
        else:
            dest.write_text(text,encoding='ascii',newline='')
    print('4 paired releases, 2400 new frames, 64 first steps')
    return data,steps,initial


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check',action='store_true')
    mode.add_argument('--audit',action='store_true')
    args = parser.parse_args()
    if not (args.check or args.audit):
        exe = trip.gap.compile_probe()
        runs.mkdir(parents=True,exist_ok=True)
        def run(d):
            for r in trip.radii:
                subprocess.run([exe,runs/f'{d}-{r}',str(r),d,'velocity','30'],check=True)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(run,arrival.approaches))
    audit(archive if args.audit else runs)
