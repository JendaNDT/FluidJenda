"""Prepare the block with a constant wall fraction, then measure the next 100 ms."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from statistics import fmean, pstdev
import subprocess
import sys
from zipfile import ZipFile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Calibration import series as calibration

gravity = calibration.gravity
velocity = gravity.velocity
trip = velocity.trip
hold = trip.sink.hold
levels, cases = calibration.levels, calibration.cases
close = calibration.close
build = repo/'build/prepared'
runs = build/'series'
archive = repo/'docs/protokoly/priprava'
jobs = [(d,r,p) for d,r in cases for p in levels]
trace_fields = ['direction','radius_mm',*calibration.fields]
prep_fields = ('direction radius_mm percent frame time_s gap_mm total_ml first_N arrival_N '
               'last_N last_rms_mm_s last_below_ml last_second_mean_N last_second_sd_N').split()


def prepare(gap,base,d,r,p):
    subprocess.run([gap,base,str(r),d,'prepared','30',str(p)],check=True)


def measure(probe,base,p,quick=False):
    subprocess.run([probe,str(base)+'.csv.state',str(base)+'-force.csv',
                    *(['lattice'] if quick else []),str(p)],check=True)


def inspect(path,d,r):
    end = velocity.release(d)
    rows = trip.gap.read(path,end,stop_stage=hold.stages[d],release_frame=end,layers=3)
    trip.depth.initial.check_spacing(rows,9)
    for row in rows:
        hold.check_layer(row,r)
        trip.depth.check_cover(row,30)
    last = rows[-1]
    final = [row['water_N'] for row in rows[-60:]]
    return [end,end/60,last['gap_mm'],last['total_ml'],rows[1]['water_N'],
            rows[hold.arrival(d)]['water_N'],last['water_N'],last['rms_mm_s'],
            last['below_ml'],fmean(final),pstdev(final)]


def collect():
    records,preparations = [],[]
    for d,r,p in jobs:
        path = runs/f'{d}-{r}-{p}.csv'
        preparations.append([d,r/10,p,*inspect(path,d,r)])
        rows = list(gravity.read(runs/f'{d}-{r}-{p}-force.csv',calibration.fields))
        if len(rows)!=calibration.ticks or any(row['percent']!=p for row in rows):
            raise ValueError(f'Incorrect measurement for {path}')
        records.extend([d,r/10,*row.values()] for row in rows)
    gravity.write(runs/'traces.csv',trace_fields,records)
    gravity.write(runs/'preparation.csv',prep_fields,preparations)


def verify_preparations(rows):
    if len(rows)!=len(jobs):
        raise ValueError('Missing preparation')
    first = {}
    for (d,r,p),row in zip(jobs,rows):
        if (row['direction'],row['radius_mm'],row['percent'])!=(d,r/10,p):
            raise ValueError('Incorrect sequence of preparations')
        for field,value in [('frame',velocity.release(d)),('time_s',velocity.release(d)/60),
                            ('gap_mm',47.5),('total_ml',13122)]:
            close(row[field],value)
        if min(row['last_rms_mm_s'],row['last_second_sd_N'])<0 or not 0<row['last_below_ml']<13122:
            raise ValueError('Invalid preparation measurements')
        # Both routes begin in the same tank and diverge later.
        close(row['first_N'],first.setdefault((r,p),row['first_N']))
    for r in trip.radii:
        if len({first[r,p] for p in levels})!=len(levels):
            raise ValueError('Wall fractions indistinguishable in first frame')


def grouped(folder):
    result = {key:[] for key in cases}
    for row in gravity.read(folder/'traces.csv',trace_fields):
        result[row.pop('direction'),row.pop('radius_mm')*10].append(row)
    return result


def tables(data,previous):
    yield from calibration.tables(data)
    before = list(calibration.tables(previous))[-1][2]
    after = list(calibration.tables(data))[-1][2]
    columns = 'percent start_ms end_ms delta_mae_N delta_sd_N delta_spread_N'
    yield 'changes',columns,[[*a[:3],*(a[i]-b[i] for i in (5,6,7))] for a,b in zip(after,before)]


def audit(folder):
    previous = calibration.audit(calibration.archive)
    reference = grouped(calibration.archive)
    verify_preparations(list(gravity.read(folder/'preparation.csv',prep_fields)))
    data = {}
    for key,rows in grouped(folder).items():
        # v49 prepared every run at 50%. The whole 50% trajectory must match,
        # including the signed face contributions, speed and volume.
        controls = reference[key]
        for row,control in zip(rows,controls):
            if control['percent']==50:
                for field in calibration.fields:
                    close(row[field],control[field])
        calibration.verify(rows,{k:controls[calibration.ticks][k[:-1]]/480 for k in gravity.fields})
        for p in levels:
            data[(*key,p)] = [row['water_N'] for row in rows if row['percent']==p]
    for name,columns,values in tables(data,previous):
        if folder==runs:
            gravity.write(folder/(name+'.csv'),columns.split(),values)
        gravity.check_table(folder,name,columns.split(),values)
    print('12 preparations, 576 steps, 192 control steps and all changes vs v49 verified')
    return data


def compile_probes():
    core = build.parent/'core'
    subprocess.run(['cmake','-S',repo,'-B',core,'-DCMAKE_BUILD_TYPE=Release'],check=True)
    subprocess.run(['cmake','--build',core,'--config','Release','--target','GapProbe','CalibrationProbe'],check=True)
    def locate(name):
        return next(p/f for p in (core,core/'Release') for f in (name,name+'.exe') if (p/f).is_file())
    return locate('GapProbe'),locate('CalibrationProbe')


def capture(states,workers):
    gap,probe = compile_probes()
    runs.mkdir(parents=True,exist_ok=True)
    def run(job):
        d,r,p = job
        base = runs/f'{d}-{r}-{p}'
        if states:
            with ZipFile(states) as z:
                for suffix in ('.csv','.csv.state'):
                    member = z.getinfo('runs/'+base.name+suffix)
                    if member.file_size>4000000:
                        raise ValueError('Oversized trajectory or state')
                    Path(str(base)+suffix).write_bytes(z.read(member))
        else:
            prepare(gap,base,d,r,p)
        measure(probe,base,p)
    with ThreadPoolExecutor(max_workers=workers) as pool:
        list(pool.map(run,jobs))


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--audit',action='store_true',help='check committed tables')
    mode.add_argument('--fresh',action='store_true',help='run all twelve preparations from the lattice')
    mode.add_argument('--states',type=Path,help='replay the measurements from Priprava-data.zip')
    mode.add_argument('--check',action='store_true',help='rebuild tables from local runs')
    parser.add_argument('--workers',type=int,default=2)
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        if not args.check:
            capture(args.states,args.workers)
        collect()
        audit(runs)
