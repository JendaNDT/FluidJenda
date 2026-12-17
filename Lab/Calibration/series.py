"""Measure 100 ms of sustained block reaction after switching wall support."""
from pathlib import Path
from statistics import fmean, pstdev
import argparse
import subprocess
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Pairing import series as pairing

gravity = pairing.gravity
build = repo/'build/calibration'
runs = build/'series'
archive = repo/'docs/protokoly/kalibrace'
cases, radii = pairing.cases, pairing.radii
levels = (40,50,60)
ticks = 48
windows = ((0,48),(0,24),(24,48))
target = pairing.buoyancy
fields = ('percent tick time_ms bottom_contact_N bottom_density_N top_contact_N top_density_N '
          'bottom_N top_N water_N rms_mm_s total_ml').split()


def close(actual,expected,tol=1e-9):
    if not abs(actual-expected)<tol:
        raise ValueError(f'{actual} differs from {expected}')


def verify(rows,reference):
    if len(rows)!=ticks*len(levels):
        raise ValueError('Missing steps')
    for index,row in enumerate(rows):
        tick = index%ticks+1
        if row['percent']!=levels[index//ticks] or row['tick']!=tick:
            raise ValueError('Incorrect sequence or level')
        close(row['time_ms'],1000*tick/480)
        close(row['total_ml'],13122)
        if row['rms_mm_s']<0:
            raise ValueError('Negative RMS speed')
        for side in ('bottom','top'):
            c,d = row[side+'_contact_N'],row[side+'_density_N']
            if min(c,d)<-1e-9:
                raise ValueError('Invalid face impulse')
            close(c+d,row[side+'_N'])
        close(row['water_N'],row['bottom_N']-row['top_N'])
        if tick==1 and row['percent']==50:
            for field in gravity.fields:
                close(row[field[:-1]],480*reference[field],1e-8)


def capture(exe,states):
    runs.mkdir(parents=True,exist_ok=True)
    for d,r,state,_ in pairing.checkpoints(states):
        subprocess.run([exe,state,runs/f'{d}-{r}.csv'],check=True)


def collect():
    records = []
    for d,r in cases:
        for row in gravity.read(runs/f'{d}-{r}.csv',fields):
            records.append([d,r/10,*row.values()])
    gravity.write(runs/'traces.csv',['direction','radius_mm',*fields],records)


def metrics(series):
    bias = fmean(series)-target
    return (fmean(series),bias,fmean(abs(x-target) for x in series),
            pstdev(series),min(series),max(series))


def tables(data):
    trajectories,history,summary = [],[],[]
    for p in levels:
        for r in radii:
            for j in range(ticks):
                a,b = (data[d,r,p][j] for d in ('down','up'))
                history.append([p,r/10,j+1,(j+1)*1000/480,a,b,b-a,abs(b-a)])
        for first,end in windows:
            start_ms,end_ms = first*1000/480,end*1000/480
            stats = []
            for d,r in cases:
                values = data[d,r,p][first:end]
                stats.append(metrics(values))
                trajectories.append([d,r/10,p,start_ms,end_ms,*stats[-1]])
            # Average the within-run deviations, so the two arrival histories
            # never contribute to the reported temporal fluctuation.
            spread = [abs(a-b) for r in radii for a,b in
                      zip(data['down',r,p][first:end],data['up',r,p][first:end])]
            summary.append([p,start_ms,end_ms,*(fmean(col) for col in list(zip(*stats))[:4]),
                            fmean(spread),max(spread)])
    yield 'cases',('direction radius_mm percent start_ms end_ms mean_N bias_N mae_N '
                   'sd_N min_N max_N'),trajectories
    yield 'history',('percent radius_mm tick time_ms from_above_N from_below_N '
                     'below_minus_above_N spread_N'),history
    yield 'summary',('percent start_ms end_ms mean_N bias_N mae_N mean_sd_N '
                     'mean_spread_N max_spread_N'),summary


def audit(folder):
    controls,_ = gravity.audit(gravity.archive)
    traces = {case:[] for case in cases}
    for row in gravity.read(folder/'traces.csv',['direction','radius_mm',*fields]):
        traces[row.pop('direction'),row.pop('radius_mm')*10].append(row)
    data = {}
    for key,rows in traces.items():
        verify(rows,controls[key][4])
        for p in levels:
            data[(*key,p)] = [row['water_N'] for row in rows if row['percent']==p]
    for name,columns,values in tables(data):
        if folder==runs:
            gravity.write(folder/(name+'.csv'),columns.split(),values)
        gravity.check_table(folder,name,columns.split(),values)
    print('12 continuous runs, 576 force balances, 288 arrival comparisons and 3 windows verified')
    return data


def compile_probe():
    core = build.parent/'core'
    subprocess.run(['cmake','-S',repo,'-B',core,'-DCMAKE_BUILD_TYPE=Release'],check=True)
    subprocess.run(['cmake','--build',core,'--target','CalibrationProbe','--config','Release'],check=True)
    return next(p/name for p in (core,core/'Release') for name in ('CalibrationProbe','CalibrationProbe.exe')
                if (p/name).is_file())


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--audit',action='store_true',help='check committed CSVs')
    mode.add_argument('--states',type=Path,help='data ZIP from v46–v49 or folder of .csv.state files')
    mode.add_argument('--check',action='store_true',help='rebuild local tables from four raw CSVs')
    parser.add_argument('--probe',type=Path,help='use a prebuilt CalibrationProbe')
    args = parser.parse_args()
    if args.audit:
        audit(archive)
    else:
        if not args.check:
            source = args.states or gravity.runs
            if not source.exists():
                parser.error('Supply --states Kalibrace-data.zip or a directory of checkpoints')
            capture(args.probe or compile_probe(),source)
        collect()
        audit(runs)
