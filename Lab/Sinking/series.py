"""Measure ten seconds of vertical motion, checking the complete v40 prefix."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import io
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(repo))
from Lab.Depth import series as depth

gap, hold = depth.gap, depth.hold
build = repo/'build/sinking'
runs = build/'series'
archive = repo/'docs/protokoly/klesani'
hz, duration, overlap = 60, 10, 2
cases = hold.cases


def release(d):
    return hold.arrival(d)+hold.release


def filename(d, r):
    return f'{d}-{r}.csv'


def inspect(folder, d, r, frames=None):
    if frames is None:
        frames = release(d)+duration*hz
    rows = depth.inspect(folder/filename(d,r), d, r, 30, frames)
    previous = depth.source(depth.archive,d,r,30)
    # Include the original approach, the hold and the last free sample at t=2.
    with previous.open(encoding='ascii') as f:
        control = list(csv.DictReader(f))
    assert len(control) == release(d)+overlap*hz+1
    for i, (row, old) in enumerate(zip(rows, control)):
        for k, v in old.items():
            try:
                gap.near(row[k], float(v))
            except ValueError as exc:
                raise ValueError(f'{d}-{r}, frame {i}, {k}: {exc}') from exc
    return rows


def motion(rows, start, stop):
    """Signed displacement and total travel in mm at the recorded 60 Hz."""
    z = [row['gap_mm'] for row in rows[start:stop+1]]
    assert len(z) == stop-start+1 and stop > start
    delta = z[-1]-z[0]
    travel = sum(abs(y-x) for x,y in zip(z,z[1:]))
    span = max(z)-min(z)
    assert abs(delta) <= span+1e-10 <= travel+2e-10
    return delta, travel, span


def table(header, records):
    buf = io.StringIO()
    w = csv.writer(buf, lineterminator='\n')
    w.writerow(header)
    for record in records:
        w.writerow([f'{v:.9f}' if isinstance(v, float) else v for v in record])
    return buf.getvalue()


def seconds(data):
    fields = ('water_N bottom_N top_N bottom_error_N top_error_N contact_N density_N layer_mm_s rms_mm_s '
              'below_ml on_block_ml on_floor_ml').split()
    header = ['direction','radius_mm','second','first_frame','last_frame','gap_mm','shift_mm',
              'change_mm','travel_mm','span_mm','mean_velocity_mm_s','end_velocity_mm_s',
              'peak_speed_mm_s',*fields,'net_N','error_N','min_mm','gap_min_mm']
    out = []
    for (d,r), rows in data.items():
        total = 0.
        for second in range(1, duration+1):
            stop = release(d)+second*hz
            start = stop-hz
            delta, travel, span = motion(rows,start,stop)
            total += delta
            # Impulses stored at frame k belong to (k-1, k]. Do not reuse
            # the last held impulse or count a boundary frame twice.
            part = rows[start+1:stop+1]
            last = rows[stop]
            means = [fmean(row[k] for row in part) for k in fields]
            dv = (last['velocity_mm_s']-rows[start]['velocity_mm_s'])/1000
            net = means[0]-gap.weight
            gap.near(net, gap.mass*dv, 1e-8)
            gap.near(means[3]-means[4], means[0]-gap.buoyancy)
            gap.near(total, last['shift_mm'])
            out.append([d,r/10,second,start+1,stop,last['gap_mm'],last['shift_mm'],
                        delta,travel,span,delta*hz/(stop-start),last['velocity_mm_s'],
                        max(abs(row['velocity_mm_s']) for row in part), *means,net,means[0]-gap.buoyancy,
                        min(row['min_mm'] for row in part),min(row['gap_min_mm'] for row in part)])
    return table(header,out)


def summary(data):
    header = ['direction','radius_mm','from_s','to_s','gap_start_mm','gap_end_mm','change_mm',
              'travel_mm','span_mm','mean_velocity_mm_s','end_velocity_mm_s','water_N',
              'bottom_N','top_N','layer_mm_s','net_N','error_N']
    out = []
    for (d,r), rows in data.items():
        for lo,hi in ((0,overlap),(overlap,duration),(5,duration),(8,duration),(9,duration),(0,duration)):
            start,stop = release(d)+lo*hz, release(d)+hi*hz
            delta, travel, span = motion(rows,start,stop)
            part = rows[start+1:stop+1]
            means = [fmean(row[k] for row in part) for k in ('water_N','bottom_N','top_N','layer_mm_s')]
            out.append([d,r/10,lo,hi,rows[start]['gap_mm'],rows[stop]['gap_mm'],delta,travel,span,
                        delta/(hi-lo),rows[stop]['velocity_mm_s'],*means,
                        means[0]-gap.weight,means[0]-gap.buoyancy])
    return table(header,out)


def audit(folder):
    data = {case: inspect(folder,*case) for case in cases}
    for r in gap.radii:
        count = hold.arrival('down')+28
        assert data['down',r][:count] == data['up',r][:count]
    for report in (seconds, summary):
        path = folder/(report.__name__+'.csv')
        text = report(data)
        if folder == archive:
            assert path.read_text(encoding='ascii') == text, path
        else:
            path.write_text(text, encoding='ascii')
    n = sum(map(len,data.values()))
    verified = sum(release(d)+overlap*hz+1 for d,r in data)
    print(f'{len(data)} trials, {n} frames, {8*(n-len(data))} substeps, {verified} v40 matches')
    return data


def simulate(exe, folder, d, r, *args):
    subprocess.run([exe, folder/filename(d,r), str(r), d, 'sink', '30', *args], check=True)


def fresh(exe):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for d,r in cases:
            simulate(exe,folder,d,r,'4')
            inspect(folder,d,r,4)
        bad = folder/'bad.csv'
        for args in (['sink'], ['sink','0'], ['sink','30','0'], ['sink','30','1054'],
                     ['sink','30','2s'], ['depth','30','574']):
            result = subprocess.run([exe,bad,'48','down',*args])
            assert result.returncode == 2 and not bad.exists()


def main():
    parser = argparse.ArgumentParser()
    group = parser.add_mutually_exclusive_group()
    group.add_argument('--audit', action='store_true')
    group.add_argument('--check', action='store_true')
    group.add_argument('--fresh', type=Path)
    args = parser.parse_args()
    if args.fresh:
        fresh(args.fresh.resolve())
        return
    if not (args.check or args.audit):
        exe = gap.compile_probe()
        runs.mkdir(parents=True, exist_ok=True)
        with ThreadPoolExecutor(2) as pool:
            list(pool.map(lambda case: simulate(exe,runs,*case),
                          [('up',48),('down',48),('up',38),('down',38)]))
    audit(archive if args.audit else runs)


if __name__ == '__main__':
    main()
