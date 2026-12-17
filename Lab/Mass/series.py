"""One held state, three masses. Use the verified v41 trace as heavy control."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Sinking import series as sink

gap, depth, hz = sink.gap, sink.depth, sink.hz
cases = sink.cases
masses = (1694, 2025, 2356)
frames = hz*sink.duration
build = repo/'build/mass'
runs = build/'series'
archive = repo/'docs/protokoly/hmotnost'
steps_header = 'step dt_s gap_mm bottom_Ns top_Ns water_Ns velocity_mm_s'.split()


def filename(d, r, g):
    return f'{d}-{r}-{g}.csv'


def read_steps(path):
    with path.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        assert reader.fieldnames == steps_header
        return [{k: float(v) for k,v in row.items()} for row in reader]


def check_steps(steps, grams, frame, start=47.5):
    """Integrate the eight raw impulses without using the 60 Hz mean force."""
    assert len(steps) == 8
    v, z = 0., start
    for i, row in enumerate(steps, 1):
        assert all(math.isfinite(x) for x in row.values())
        assert row['step'] == i
        dt = row['dt_s']
        gap.near(dt, 1/480, 1e-10)
        z += v*dt
        gap.near(z, row['gap_mm'], 1e-9)
        assert row['top_Ns'] >= 0 and row['bottom_Ns'] >= 0
        gap.near(row['bottom_Ns']-row['top_Ns'], row['water_Ns'], 1e-12)
        v += 1000*(row['water_Ns']/(grams/1000)-9.81*dt)
        gap.near(v, row['velocity_mm_s'], 1e-8)
    gap.near(z, frame['gap_mm'], 1e-8)
    gap.near(v, frame['velocity_mm_s'], 1e-8)
    for k in ('bottom','top','water'):
        gap.near(sum(a[k+'_Ns'] for a in steps)*hz, frame[k+'_N'], 1e-8)


def check_first(triple):
    # The first update moves the block at its previous (zero) velocity.
    # Only after projection does the impulse accelerate the different masses.
    for field in steps_header[:-1]:
        for g in masses[:-1]:
            gap.near(triple[g][0][field], triple[2356][0][field], 1e-12)


def check_prefix(path, reference, start, count, columns):
    with path.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        assert reader.fieldnames == columns
        rows = list(reader)
    assert len(rows) == count
    for i,row in enumerate(rows, start):
        for k,v in row.items():
            gap.near(float(v), reference[i][k])


def inspect(folder, d, r, g, control, length=frames):
    release = sink.release(d)
    if g == 2356:
        return control[release:release+length+1]
    # The archive stores only the 600 new frames per light/neutral run.
    # Reattach the v41 header and frames 0 through release (both inclusive)
    # so the same v40 diagnostics cover approach, hold and free motion.
    path = folder/filename(d,r,g)
    prefix = (sink.archive/sink.filename(d,r)).read_bytes().splitlines(keepends=True)
    header,body = path.read_bytes().split(b'\n',1)
    assert header.rstrip() == prefix[0].rstrip()
    with tempfile.TemporaryDirectory() as tmp:
        full = Path(tmp)/path.name
        full.write_bytes(b''.join(prefix[:release+2])+body)
        rows = depth.inspect(full, d, r, 30, release+length, mass_kg=g/1000)
    return rows[release:]


def overview(data, impulses):
    columns = ('direction radius_mm mass_g weight_N static_net_N first_water_Ns first_net_Ns '
               'first_velocity_mm_s frame1_velocity_mm_s shift_1s_mm shift_2s_mm shift_10s_mm '
               'change_2_10_mm change_9_10_mm travel_mm min_shift_mm max_shift_mm '
               'gap_10s_mm min_cover_mm min_side_cover_mm min_spacing_mm').split()
    output = []
    for (d,r,g), rows in data.items():
        w = g/1000*9.81
        a = impulses[d,r,g][0]
        shifts = [x['shift_mm'] for x in rows]
        output.append([d,r/10,g,w,gap.buoyancy-w,a['water_Ns'],a['water_Ns']-w*a['dt_s'],
                       a['velocity_mm_s'],rows[1]['velocity_mm_s'],shifts[hz],shifts[2*hz],
                       shifts[-1],shifts[-1]-shifts[2*hz],shifts[-1]-shifts[-1-hz],
                       sink.motion(rows,0,frames)[1],min(shifts),max(shifts),rows[-1]['gap_mm'],
                       *(min(x[k] for x in rows) for k in ('cover_mm','side_cover_mm','min_mm'))])
    return sink.table(columns, output)


def windows(data):
    fields = ('bottom_N top_N water_N bottom_error_N top_error_N contact_N density_N '
              'layer_mm_s rms_mm_s').split()
    columns = ['direction','radius_mm','mass_g','from_s','to_s','change_mm','travel_mm',
               'mean_velocity_mm_s','end_velocity_mm_s',*fields,'net_N','error_N']
    output = []
    ranges = [(0,1),(0,12),(0,120),(120,600),(0,600)] + [(b-hz,b) for b in range(hz,frames+1,hz)]
    for (d,r,g),rows in data.items():
        for start,stop in ranges:
            dt = (stop-start)/hz
            delta,travel,_ = sink.motion(rows,start,stop)
            part = rows[start+1:stop+1]
            means = [fmean(a[k] for a in part) for k in fields]
            net = means[2]-9.81*g/1000
            dv = (rows[stop]['velocity_mm_s']-rows[start]['velocity_mm_s'])/1000
            gap.near(net*dt,g/1000*dv,1e-8)
            output.append([d,r/10,g,start/hz,stop/hz,delta,travel,delta/dt,rows[stop]['velocity_mm_s'],
                           *means,net,means[2]-gap.buoyancy])
    return sink.table(columns,output)


def load_impulses(folder):
    path = folder/'steps.csv'
    keys = [(d,r,g) for d,r in cases for g in masses]
    if folder != archive:
        data = {key: read_steps(folder/(filename(*key)+'.steps')) for key in keys}
        with path.open('w',encoding='ascii',newline='') as f:
            writer = csv.writer(f,lineterminator='\n')
            writer.writerow(['direction','radius_mm','mass_g',*steps_header])
            for (d,r,g), group in data.items():
                for step in group:
                    writer.writerow([d,r/10,g,int(step['step']),*(step[k] for k in steps_header[1:])])
    groups = {key: [] for key in keys}
    with path.open(encoding='ascii') as f:
        reader = csv.DictReader(f)
        assert reader.fieldnames == ['direction','radius_mm','mass_g',*steps_header]
        for row in reader:
            key = row['direction'], float(row['radius_mm'])*10, int(row['mass_g'])
            groups[key].append({k: float(row[k]) for k in steps_header})
    return groups


def audit(folder):
    data, impulses = {}, load_impulses(folder)
    for d,r in cases:
        control = sink.inspect(sink.archive,d,r)
        release = sink.release(d)
        if folder != archive:
            with (sink.archive/sink.filename(d,r)).open(encoding='ascii') as old:
                columns = csv.DictReader(old).fieldnames
            check_prefix(folder/sink.filename(d,r),control,0,release+1,columns)
            check_prefix(folder/filename(d,r,2356),control,release+1,1,columns)
        for g in masses:
            key = d,r,g
            rows = inspect(folder,d,r,g,control)
            check_steps(impulses[key],g,rows[1])
            data[key] = rows
        check_first({g:impulses[d,r,g] for g in masses})
    for name,text in [('overview',overview(data,impulses)),('windows',windows(data))]:
        path = folder/(name+'.csv')
        if folder == archive:
            assert path.read_text(encoding='ascii') == text, path
        else:
            path.write_text(text,encoding='ascii')
    print(f'{len(data)} traces, {len(data)*frames} free frames, {len(impulses)*8} initial steps')
    return data,impulses


def simulate(exe, folder, d, r, *args):
    subprocess.run([exe, folder/f'{d}-{r}', str(r), d, 'mass','30',*args],check=True)


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit',action='store_true')
    group.add_argument('--check',action='store_true')
    args = parser.parse_args()
    if not (args.check or args.audit):
        exe = gap.compile_probe()
        runs.mkdir(parents=True,exist_ok=True)
        def pair(params):
            for d,r in params:
                simulate(exe,runs,d,r)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(pair,[(('up',48),('down',38)),(('down',48),('up',38))]))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
