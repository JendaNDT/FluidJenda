"""Close the held-block study with a matched speed sweep at 2.5 mm."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import gzip
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Excursion import series as baseline

gravity,near = baseline.gravity,baseline.near
build = repo/'build/speed'
runs = build/'series'
archive = repo/'docs/protokoly/tempo'
durations = (150,300,600)
offsets = (0,2500,-2500)
cases = tuple(baseline.hashes)
jobs = [(d,r,u,t) for t in durations for d,r in cases for u in offsets]
area = .15*.15
labels = ['leg_ms',*baseline.labels]


def turn(ms):
    return ms*60//1000


def filename(d,r,u,t):
    return f'{d}-{r}-{u}-{t}.csv'


def collect():
    records = []
    for d,r,u,t in jobs:
        rows = list(gravity.read(runs/filename(d,r,u,t),baseline.fields))
        baseline.verify(rows,u,leg_frames=turn(t))
        records.extend([t,d,r/10,*row.values()] for row in rows)
    path = runs/'traces.csv'
    gravity.write(path,labels,records)
    (runs/'traces.csv.gz').write_bytes(gzip.compress(path.read_bytes(),mtime=0))


def tables(data):
    cases_out,pairs,summary = [],[],[]
    for ms in baseline.windows:
        for t in durations:
            # End-exclusive indices. Skip both legs and keep six whole frames.
            back = 2*turn(t)
            stop = back+ms*60//1000
            gaps,pressures,deltas,errors = [],[],[],[]
            for d,r in cases:
                def mean(u,field):
                    return fmean(row[field] for row in data[d,r,u,t][stop-6:stop])
                forces = {u:mean(u,'water_N') for u in offsets}
                bottom = {u:mean(u,'bottom_N')/area for u in offsets}
                for u in offsets:
                    delta = forces[u]-forces[0]
                    if u:
                        deltas.append(abs(delta))
                        errors.append(abs(forces[u]-baseline.target))
                    cases_out.append([d,r/10,t,u/1000,ms,forces[u],delta,bottom[u],
                                      bottom[u]-bottom[0],mean(u,'top_N'),mean(u,'rms_mm_s')])
                net = forces[2500]-forces[-2500]
                dp = bottom[2500]-bottom[-2500]
                top = mean(2500,'top_N')-mean(-2500,'top_N')
                near(net,dp*area-top)
                gaps.append(abs(net))
                pressures.append(abs(dp))
                pairs.append([d,r/10,t,ms,net,dp,dp*area,top])
            summary.append([t,3750/t,ms,fmean(gaps),min(gaps),max(gaps),fmean(pressures),
                            fmean(deltas),fmean(errors)])
    yield 'cases',('direction radius_mm leg_ms offset_mm end_ms force_N delta_N bottom_Pa '
                   'delta_bottom_Pa top_N rms_mm_s'),cases_out
    yield 'pairs',('direction radius_mm leg_ms end_ms net_diff_N bottom_diff_Pa '
                   'bottom_diff_N top_diff_N'),pairs
    yield 'summary',('leg_ms peak_mm_s end_ms mean_gap_N min_gap_N max_gap_N mean_gap_Pa '
                     'mean_abs_delta_N mean_abs_error_N'),summary


def audit(folder):
    previous = baseline.audit(baseline.archive)
    data = {job:[] for job in jobs}
    with tempfile.TemporaryDirectory() as tmp:
        path = Path(tmp)/'traces.csv'
        path.write_bytes(gzip.decompress((folder/'traces.csv.gz').read_bytes()))
        for row in gravity.read(path,labels):
            key = (row.pop('direction'),row.pop('radius_mm')*10,row['offset_mm']*1000,row.pop('leg_ms'))
            data[key].append(row)
    for (d,r,u,t),rows in data.items():
        baseline.verify(rows,u,leg_frames=turn(t))
        if t==150 and rows!=previous[d,r,u]:
            raise ValueError(f'v51 mismatch: {d} {r} {u}')
        if u==0 and rows!=data[d,r,u,600][:len(rows)]:
            raise ValueError('Still controls differ before the shorter run ends')
    for name,columns,values in tables(data):
        if folder==runs:
            gravity.write(folder/(name+'.csv'),columns.split(),values)
        gravity.check_table(folder,name,columns.split(),values)
    print('36 trajectories, 12312 frames, 12 v51 matches and still controls verified')
    return data


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--audit',action='store_true',help='validate archived trajectories and tables')
    mode.add_argument('--check',action='store_true',help='rebuild tables from local runs')
    mode.add_argument('--states',type=Path,help='v50, v51 or v52 ZIP or checkpoint directory')
    parser.add_argument('--workers',type=int,default=2)
    parser.add_argument('--probe',type=Path,help='prebuilt v52 ExcursionProbe')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        if args.states:
            states = baseline.checkpoints(args.states)
            probe = args.probe or baseline.compile_probe()
            runs.mkdir(parents=True,exist_ok=True)
            def run(job):
                d,r,u,t = job
                subprocess.run([probe,states[d,r],runs/filename(*job),str(u),str(t)],check=True)
            with ThreadPoolExecutor(max_workers=args.workers) as pool:
                list(pool.map(run,jobs))
        collect()
        audit(runs)
