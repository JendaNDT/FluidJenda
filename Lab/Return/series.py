"""One common held state per clearance, three matched return paths."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Mass import series as mass

sink, gap, depth = mass.sink, mass.gap, mass.depth
build = repo/'build/return'
runs = build/'series'
archive = repo/'docs/protokoly/navrat'
directions = {'still':0,'rise':1,'dip':-1}
radii = gap.radii
hz, leg, hold, free = 60, 9, 300, 600
back = 2*leg
release = back+hold
end = release+free
grams = 2025
weight = grams/1000*9.81


def filename(r, path):
    return f'{r}-{path}.csv'


def prescribed(index, sign, duration=leg, origin=47.5):
    """Independent cubic in the time of each leg, position and velocity in mm."""
    if index>=2*duration:
        return origin,0.
    returning = index>=duration
    u = index/duration-int(returning)
    offset = u*u*(3-2*u)
    speed = u*(1-u)*6*hz/duration
    return (origin+sign*2.5*(1-offset if returning else offset),
            sign*2.5*(-speed if returning else speed))


def validate(rows, radius, path, *, quick=False, approach='down'):
    base, turn, stop, height = (0,2,5,50.) if quick else (sink.release(approach),leg,release,47.5)
    velocity = 0.
    depth.initial.check_spacing(rows,9,first_frame=base+1)
    for i,row in enumerate(rows,1):
        assert all(math.isfinite(x) for x in row.values())
        assert row['frame']==base+i and row['stage']==(0 if quick else sink.hold.stages[approach])
        gap.check_frame(row,3)
        sink.hold.check_layer(row,radius)
        depth.check_cover(row,30)
        if i<=stop:
            z,v = prescribed(i,directions[path],turn,height)
            gap.near(row['gap_mm'],z)
            gap.near(row['velocity_mm_s'],v)
        else:
            velocity += (row['water_N']-weight)*1000/(grams/1000*hz)
            gap.near(row['velocity_mm_s'],velocity)


def read(path):
    with path.open(encoding='ascii') as f:
        return [{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]


def replay(folder, radius, old_steps, steps, approach, archived):
    """Check that the branch point replays the neutral v42 release exactly."""
    start = sink.release(approach)
    control = sink.inspect(sink.archive,approach,radius)
    original = mass.inspect(mass.archive,approach,radius,grams,control)
    if not archived:
        with (sink.archive/sink.filename(approach,radius)).open(encoding='ascii') as f:
            columns = csv.DictReader(f).fieldnames
        mass.check_prefix(folder/f'{radius}.csv',control,0,start+1,columns)
        mass.check_prefix(folder/filename(radius,'check'),original,1,1,columns)
    mass.check_steps(steps,grams,original[1])
    for old,new in zip(old_steps,steps):
        for k in mass.steps_header:
            gap.near(old[k],new[k],1e-9)
    return control[start]


def impulses(folder, archived):
    file = folder/'steps.csv'
    keys = [(r,p) for r in radii for p in ('check',*directions)]
    if not archived:
        with file.open('w',encoding='ascii',newline='') as f:
            writer = csv.writer(f,lineterminator='\n')
            writer.writerow(['radius_mm','path',*mass.steps_header])
            for r,p in keys:
                for step in mass.read_steps(folder/(filename(r,p)+'.steps')):
                    writer.writerow([r/10,p,*(step[k] for k in mass.steps_header)])
    out = {k:[] for k in keys}
    with file.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        assert reader.fieldnames==['radius_mm','path',*mass.steps_header]
        for row in reader:
            key = float(row['radius_mm'])*10,row['path']
            out[key].append({k:float(row[k]) for k in mass.steps_header})
    return out


def mean(rows,field,lo,hi):
    return fmean(v[field] for v in rows[lo+1:hi+1])


def overview(data,steps):
    header = ('radius_mm path held_water_N held_net_N held_minus_still_N held_bottom_N held_top_N '
              'held_layer_mm_s first_water_Ns first_net_Ns first_velocity_mm_s frame1_velocity_mm_s '
              'shift_025s_mm shift_1s_mm shift_2s_mm shift_10s_mm minus_still_2s_mm '
              'minus_still_10s_mm change_last_s_mm travel_mm min_cover_mm min_side_cover_mm '
              'min_spacing_mm').split()
    output = []
    for (r,p),rows in data.items():
        ref = data[r,'still']
        a = steps[r,p][0]
        water,bottom,top,layer = (mean(rows,k,release-12,release)
                                  for k in ('water_N','bottom_N','top_N','layer_mm_s'))
        control = mean(ref,'water_N',release-12,release)
        output.append([r/10,p,water,water-weight,water-control,bottom,top,layer,
                       a['water_Ns'],a['water_Ns']-weight*a['dt_s'],a['velocity_mm_s'],
                       rows[release+1]['velocity_mm_s'],
                       *(rows[release+i]['shift_mm'] for i in (15,60,120,600)),
                       *(rows[i]['gap_mm']-ref[i]['gap_mm'] for i in (release+120,end)),
                       rows[end]['gap_mm']-rows[end-60]['gap_mm'],
                       sink.motion(rows,release,end)[1],
                       *(min(x[k] for x in rows) for k in ('cover_mm','side_cover_mm','min_mm'))])
    return sink.table(header,output)


def windows(data):
    fields = ('water_N bottom_N top_N bottom_error_N top_error_N contact_N density_N '
              'layer_mm_s rms_mm_s below_ml on_block_ml on_floor_ml').split()
    header = ['radius_mm','path','phase','from_s','to_s','change_mm','travel_mm',
              'end_velocity_mm_s',*fields,'water_minus_weight_N','minus_still_N']
    periods = [('out',0,leg),('back',leg,back),('held_end',release-12,release)]
    periods += [('held',i,i+hz) for i in range(back,release,hz)]
    periods += [('free',release,release+n) for n in (1,12,120,600)]
    periods += [('free',i,i+hz) for i in range(release,end,hz)]
    output = []
    for (r,p),rows in data.items():
        for phase,lo,hi in periods:
            change,travel,_ = sink.motion(rows,lo,hi)
            values = [mean(rows,k,lo,hi) for k in fields]
            force = values[0]-weight
            gap.near(values[3]-values[4],force)
            if phase=='free':
                dv = rows[hi]['velocity_mm_s']-rows[lo]['velocity_mm_s']
                gap.near(force*(hi-lo)/hz,grams*dv/1e6,1e-8)
            control = mean(data[r,'still'],'water_N',lo,hi)
            output.append([r/10,p,phase,(lo-release)/hz,(hi-release)/hz,change,travel,
                           rows[hi]['velocity_mm_s'],*values,force,values[0]-control])
    return sink.table(header,output)


def audit(folder, *, approach='down', archived=None):
    if archived is None:
        archived = folder==archive
    data = {}
    steps,old_steps = impulses(folder,archived),mass.load_impulses(mass.archive)
    for r in radii:
        common = replay(folder,r,old_steps[approach,r,grams],steps[r,'check'],approach,archived)
        for p in directions:
            rows = read(folder/filename(r,p))
            assert len(rows)==end
            validate(rows,r,p,approach=approach)
            mass.check_steps(steps[r,p],grams,rows[release])
            data[r,p] = [common,*rows]
    for name,text in [('overview',overview(data,steps)),('windows',windows(data))]:
        file = folder/(name+'.csv')
        if archived:
            assert file.read_text(encoding='ascii')==text, file
        else:
            file.write_text(text,encoding='ascii')
    print(f'{len(data)} paths, {len(data)*end} new frames, {len(steps)*8} impulses')
    return data,steps


def simulate(folder, approach):
    exe = gap.compile_probe()
    folder.mkdir(parents=True,exist_ok=True)
    def run(r):
        subprocess.run([exe,folder/str(r),str(r),approach,'return','30'],check=True)
    with ThreadPoolExecutor(2) as pool:
        list(pool.map(run,radii))


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--check',action='store_true')
    group.add_argument('--audit',action='store_true')
    args = parser.parse_args()
    if not (args.check or args.audit):
        simulate(runs,'down')
    audit(archive if args.audit else runs)


if __name__=='__main__':
    main()
