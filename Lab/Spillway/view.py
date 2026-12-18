"""Audit the measured samples and embed both orthographic views in one file."""
import csv
import json
import math
import sys
from pathlib import Path


def rows(path):
    with path.open(encoding='utf-8',newline='') as stream:
        return list(csv.DictReader(stream))


def require(ok,where):
    if not ok:
        raise ValueError(where)


def load(root,meta):
    folder=root/meta['run']
    factor=int(meta['factor'])
    series=rows(folder/'flow.csv')
    events=rows(folder/'events.csv')
    require([int(r['frame']) for r in series]==list(range(181))+[1800],'frames')
    require(len(events)==90*factor**3==int(meta['impacts']),'impacts')
    require(sorted(int(e['id']) for e in events)==list(range(1,len(events)+1)),'IDs')
    require(abs(sum(float(e['mass_kg']) for e in events)-.09)<1.e-10,'mass')
    require(float(meta['max_error_ml'])<1.e-5,'balance')
    frames=[]
    for i,r in enumerate(series):
        f={k:float(v) for k,v in r.items()}
        require(abs(f['upper_ml']+f['flying_ml']+f['landed_ml']-720)<1.e-5,'stock')
        require(all(math.isfinite(x) for x in f.values()),'finite')
        if i==181:
            require(abs(f['landed_ml']-90)<1.e-5 and f['air']==f['water']==0,'60s')
            break
        f.update(w=[],s=[],a=[],patches=[])
        frames.append(f)
    for p in rows(folder/'points.csv'):
        frames[int(p['frame'])][p['kind']].append([round(float(p[k]),7) for k in ('x','y','z','radius')])
    for p in rows(folder/'surface.csv'):
        if int(p['frame'])>=181:
            continue
        require(all(0<=float(p[k])<=1 for k in ('coverage','haze','brightening')),'optics')
        frames[int(p['frame'])]['patches'].append([float(p[k]) for k in ('column','row','coverage','haze')])
    for f in frames:
        require(all(f[k]==len(f[j]) for k,j in [('water','w'),('air','a'),('spray','s')]),'point counts')
        require(abs(f['water']/factor**3-f['flying_ml'])<1.e-6,'flight')
        require(abs(sum(p[2] for p in f['patches'])*9/factor**2-f['foam_cm2'])<.001,'coverage')
    return dict(meta=meta,frames=frames)


if __name__=='__main__':
    root=Path(sys.argv[1])
    runs=[load(root,m) for m in rows(root/'runs.csv')]
    require(len(runs)==3,'variants')
    template=Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    data=json.dumps(runs,separators=(',',':'),allow_nan=False).replace('<','\\u003c')
    (root/'Prepad.html').write_text(template.replace('__DATA__',data),encoding='utf-8')
