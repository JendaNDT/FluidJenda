"""Align three PBF runs with the two recorded v21 surfaces without time offsets."""
import argparse
import csv
import math
from pathlib import Path
from statistics import mean

cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument('folder',type=Path)
cli.add_argument('--reference',type=Path,default=Path(__file__).resolve().parents[2]/'docs/protokoly/potok')
args = cli.parse_args()
root = args.folder.resolve()
reference = args.reference
out = root/'report'
out.mkdir(parents=True,exist_ok=True)
probes = ['inlet','side','exit','staff']


def read(path):
    with path.open(newline='',encoding='utf-8') as f:
        rows = list(csv.DictReader(f))
    if [int(r['frame']) for r in rows]!=list(range(1,50)):
        raise ValueError(f'Bad frame sequence in {path}')
    if not all(math.isfinite(float(v)) for r in rows for v in r.values()):
        raise ValueError(f'Non-finite measurement in {path}')
    return rows


def save(name,rows):
    with (out/name).open('w',newline='',encoding='utf-8') as f:
        w = csv.DictWriter(f,fieldnames=rows[0].keys(),lineterminator='\n')
        w.writeheader()
        w.writerows(rows)


levels = read(reference/'levels.csv')
runs = [('PBF20i4','20',20,4),('PBF32i4','32',32,4),('PBF','32x8',32,8)]
for name,folder,resolution,iters in runs:
    meta = read(root/folder/'particles.csv')
    surface = read(root/folder/'levels.csv')
    count = int(meta[0]['count'])
    for k,(r,m,s) in enumerate(zip(levels,meta,surface)):
        if (abs(float(m['time_s'])-k/24)>1.e-9 or abs(float(r['FJ_s'])-k/24)>5.e-7 or
                int(m['iterations'])!=iters or int(m['count'])!=count or
                abs(float(m['spacing_m'])-1/resolution)>1.e-12 or
                abs(float(m['volume_m3'])-count/resolution**3)>1.e-10 or float(s['mesh_m3'])<=0):
            raise ValueError(f'Inconsistent run {name}, frame {k+1}')
        r.update({name+'_'+key:v for key,v in s.items() if key!='frame'})
    save(name+'-particles.csv',meta)
save('levels.csv',levels)
summary = []
for label in ['FLIP','FJ']+[r[0] for r in runs]:
    staff = [float(r[label+'_staff_z_m']) for r in levels]
    errors = {p+'_mm':mean(abs(float(r[label+'_'+p+'_z_m'])-float(r['FLIP_'+p+'_z_m']))
                          for r in levels)*1000 for p in probes}
    summary.append(dict(model=label,first_above_20cm=next((k for k,z in enumerate(staff,1) if z>.2),''),
                        peak_z_m=max(staff),peak_frame=1+staff.index(max(staff)),
                        mae_mm=round(mean(errors.values()),3),**{k:round(v,3) for k,v in errors.items()}))
save('vs-flip.csv',summary)
print((out/'vs-flip.csv').read_text())
