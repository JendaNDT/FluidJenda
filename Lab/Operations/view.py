"""Generate the v60 offline report from the replay and CPU measurements."""
import csv
import json
import math
import statistics
import sys
from pathlib import Path
from compare import validate, table, require


def summary(root, partial=False):
    runs = {}
    for r in table(root, 'profile'):
        if r['metric']=='work_ms':
            runs[r['mode'],int(r['run'])] = r
    fields = ['physics_ms','query_ms','mesh_ms','copy_ms','save_ms','work_ms','sleep_ms','wall_ms',
              'allocations','peak_bytes','checkpoint_bytes']
    frames = {}
    with (root/'frames.csv').open(encoding='utf-8', newline='') as stream:
        for r in csv.DictReader(stream):
            key = r['mode'],int(r['run'])
            group = frames.setdefault(key, {f:[] for f in fields})
            require(int(r['frame'])==len(group['work_ms']), 'frame sequence')
            for f in fields:
                if f in ('save_ms','checkpoint_bytes') and int(r['checkpoint_bytes'])==0:
                    continue
                x=float(r[f])
                require(math.isfinite(x) and x>=0, 'bad metric')
                group[f].append(x)
    if not partial:
        require(set(frames)==set(runs)=={(k,i) for i in range(1,4) for k in ('physics','mesh','empty')},
                'expected 3 x 3 runs')
    result=[]
    for key,group in frames.items():
        name,run=key
        meta=runs[key]
        count=len(group['work_ms'])
        require(count==int(meta['frames']) and (partial or count==7200), 'duration')
        require(name=='empty' or len(group['save_ms'])==count//60, 'save schedule')
        metrics={}
        for f, values in group.items():
            if not values:
                continue
            values.sort()
            metrics[f]=[statistics.median(values),values[math.ceil(.95*len(values))-1],
                        values[math.ceil(.99*len(values))-1],values[-1]]
        result.append(dict(name=name,run=run,count=count,elapsed=float(meta['elapsed_s']),
                           rss=int(meta['peak_process_bytes']),over=sum(t>1000/60 for t in group['work_ms']),
                           metrics=metrics))
    return result


def pack(root, partial=False):
    validate(root)
    series = [[],[],[],[]]
    for r in table(root, 'replay'):
        # Keep doubles through the JS conversion. Magnification is display-only.
        series[int(r['run'])].append([int(r['tick'])]+[float(r[k]) for k in (
            'gauge_m','wall_m','speed_m_s','z_m','hull_m','waves_J','volume_m3')]+[int(r['last_id'])])
    profiles=summary(root,partial)
    records=dict(series=series,results=table(root,'resume'),profiles=profiles,
                 events=[e for e in table(root,'events') if e['run']=='0'])
    template=Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    data=json.dumps(records,separators=(',',':'),allow_nan=False).replace('<','\\u003c')
    (root/'Provoz.html').write_text(template.replace('__MEASUREMENTS__',data),encoding='utf-8')


if __name__=='__main__':
    pack(Path(sys.argv[1]),'--partial' in sys.argv)
