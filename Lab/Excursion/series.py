"""Paired excursion and still-control experiments on four v50 checkpoints."""
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
from statistics import fmean
from zipfile import ZipFile
import argparse
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Gravity import series as gravity

build = repo/'build/excursion'
runs = build/'series'
archive = repo/'docs/protokoly/vychyleni'
hashes = {
    ('down',48):'a0595306348cf8310e18c742f3297b728f3a0b117d9fa2940e32771cec5bc8ec',
    ('up',48):'8b9029ef39f505965d140ab50bb2618f28ac80f9a74873ea1a826786392cfdc5',
    ('down',38):'6d83bd327814daa751bc10901aeeaf6bbe7186f7a45b04b6704bc8432fd71f8e',
    ('up',38):'d136d591e1cfe1dd1d32efd9ee105c1d8c316a9e482e70b08ab51b4f7e9033f8'
}
amplitudes = (500,1000,2500)  # micrometres
offsets = [0]+[s*a for a in amplitudes for s in (1,-1)]
jobs = [(d,r,u) for d,r in hashes for u in offsets]
fields = ('offset_mm frame gap_mm bottom_N top_N bottom_density_N top_density_N '
          'water_N rms_mm_s below_ml total_ml').split()
labels = ['direction','radius_mm',*fields]
target = 2.025*9.81
turn,back,end = 9,18,318
windows = (100,1000,5000)  # end times in ms after return
near = gravity.near


def verify(rows,u,quick=False,*,leg_frames=turn):
    leg,n,origin = (2,6,50.) if quick else (leg_frames,2*leg_frames+300,47.5)
    if len(rows)!=n:
        raise ValueError('Incomplete trajectory')
    for frame,row in enumerate(rows,1):
        t = min(frame,2*leg-frame)/leg if frame<2*leg else 0
        near(row['offset_mm'],u/1000)
        near(row['frame'],frame)
        near(row['gap_mm'],origin+u/1000*(3*t*t-2*t*t*t))
        near(row['total_ml'],13122)
        near(row['water_N'],row['bottom_N']-row['top_N'])
        if not (0<row['below_ml']<13122 and row['below_ml'].is_integer() and row['rms_mm_s']>=0):
            raise ValueError('Bad water volume or speed')
        for side in ('bottom','top'):
            if not 0<=row[side+'_density_N']<=row[side+'_N']+1e-10:
                raise ValueError('Invalid density or contact reaction')


def filename(d,r,u):
    return f'{d}-{r}-{u}.csv'


def collect():
    records = []
    for d,r,u in jobs:
        rows = list(gravity.read(runs/filename(d,r,u),fields))
        verify(rows,u)
        records.extend([d,r/10,*row.values()] for row in rows)
    gravity.write(runs/'traces.csv',labels,records)


def tables(data):
    cases,pairs,summary = [],[],[]
    for ms in windows:
        # Only complete frames after the block has returned enter a window.
        stop = back+ms*60//1000
        effects = {u:[] for u in offsets}
        for d,r in hashes:
            subset = {u:data[d,r,u][stop-6:stop] for u in offsets}
            def mean(u,k):
                return fmean(row[k] for row in subset[u])
            forces = {u:mean(u,'water_N') for u in offsets}
            for u,force in forces.items():
                delta = force-forces[0]
                lower = mean(u,'bottom_N')-mean(0,'bottom_N')
                upper = mean(u,'top_N')-mean(0,'top_N')
                density = sum(sign*(mean(u,side+'_density_N')-mean(0,side+'_density_N'))
                              for sign,side in [(1,'bottom'),(-1,'top')])
                near(lower-upper,delta)
                effects[u].append(delta)
                cases.append([d,r/10,u/1000,ms,force,forces[0],delta,lower,upper,
                              density,delta-density,mean(u,'below_ml')-mean(0,'below_ml'),
                              mean(u,'rms_mm_s')])
            for a in amplitudes:
                def difference(field):
                    return mean(a,field)-mean(-a,field)
                net = forces[a]-forces[-a]
                density = difference('bottom_density_N')-difference('top_density_N')
                pairs.append([d,r/10,a/1000,ms,forces[a],forces[-a],net,
                              difference('bottom_N'),difference('top_N'),density,net-density])
        for a in amplitudes:
            positive,negative = effects[a],effects[-a]
            changes = [abs(x) for x in positive+negative]
            gaps = [abs(x-y) for x,y in zip(positive,negative)]
            summary.append([a/1000,ms,fmean(positive),fmean(negative),fmean(changes),
                            max(changes),fmean(gaps),min(gaps),max(gaps)])
    yield 'cases',('direction radius_mm offset_mm end_ms force_N control_N delta_N '
                   'delta_bottom_N delta_top_N delta_density_N delta_contact_N '
                   'delta_below_ml rms_mm_s'),cases
    yield 'pairs',('direction radius_mm amplitude_mm end_ms rise_first_N dip_first_N '
                   'rise_minus_dip_N bottom_diff_N top_diff_N density_diff_N contact_diff_N'),pairs
    yield 'summary',('amplitude_mm end_ms mean_rise_delta_N mean_dip_delta_N '
                     'mean_abs_delta_N max_abs_delta_N mean_gap_N min_gap_N max_gap_N'),summary


def audit(folder):
    data = {job:[] for job in jobs}
    for row in gravity.read(folder/'traces.csv',labels):
        key = (row.pop('direction'),row.pop('radius_mm')*10,row['offset_mm']*1000)
        data[key].append(row)
    for (_,_,u),rows in data.items():
        verify(rows,u)
    for name,columns,values in tables(data):
        if folder==runs:
            gravity.write(folder/(name+'.csv'),columns.split(),values)
        gravity.check_table(folder,name,columns.split(),values)
    print('28 trajectories, 8904 frames, 24 matched excursions and three windows verified')
    return data


def compile_probe():
    core = build.parent/'core'
    subprocess.run(['cmake','-S',repo,'-B',core,'-DCMAKE_BUILD_TYPE=Release'],check=True)
    subprocess.run(['cmake','--build',core,'--config','Release','--target','ExcursionProbe'],check=True)
    return next(p/f for p in (core,core/'Release') for f in ('ExcursionProbe','ExcursionProbe.exe')
                if (p/f).is_file())


def checkpoints(source):
    folder = build/'states'
    folder.mkdir(parents=True,exist_ok=True)
    states = {}
    for (d,r),digest in hashes.items():
        name = f'{d}-{r}-50.csv.state'
        if source.is_file():
            with ZipFile(source) as z:
                member = z.getinfo('runs/'+name)
                if member.file_size>4000000:
                    raise ValueError('Oversized checkpoint')
                raw = z.read(member)
        else:
            raw = (source/name).read_bytes()
        if sha256(raw).hexdigest()!=digest:
            raise ValueError('Wrong v50 checkpoint: '+name)
        path = folder/name
        if not path.exists() or path.read_bytes()!=raw:
            path.write_bytes(raw)
        states[d,r] = path
    return states


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--audit',action='store_true',help='check committed tables')
    mode.add_argument('--states',type=Path,help='run all trajectories from a v50 or v51 ZIP')
    mode.add_argument('--check',action='store_true',help='rebuild tables from local runs')
    parser.add_argument('--workers',type=int,default=2)
    parser.add_argument('--probe',type=Path,help='use a prebuilt ExcursionProbe')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        if args.states:
            inputs = checkpoints(args.states)
            probe = args.probe or compile_probe()
            runs.mkdir(parents=True,exist_ok=True)
            def run(job):
                d,r,u = job
                subprocess.run([probe,inputs[d,r],runs/filename(d,r,u),str(u)],check=True)
            with ThreadPoolExecutor(max_workers=args.workers) as pool:
                list(pool.map(run,jobs))
        collect()
        audit(runs)
