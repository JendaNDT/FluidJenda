"""Repeat the return trial after approaching from below and pair it with v43."""
import argparse
from pathlib import Path
import sys

repo = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(repo))
from Lab.Return import series as trip

build = repo/'build/arrival'
runs = build/'series'
archive = repo/'docs/protokoly/prijezd'
approaches = ('down','up')  # initial travel towards 47.5 mm, before branching
fields = ('from_above','from_below','below_minus_above',
          'above_vs_still','below_vs_still','difference_vs_still')


def contrast(above, below, ref_above, ref_below):
    """Change between histories before/after subtracting each local control."""
    a, b = above-ref_above, below-ref_below
    return above,below,below-above,a,b,b-a


def align(a, b):
    # Compare clock times relative to the branch, not absolute frame indices.
    assert len(a)==len(b)==trip.end+1
    for i,(before,after) in enumerate(zip(a,b)):
        assert before['frame']==trip.sink.release('down')+i
        assert after['frame']==trip.sink.release('up')+i
        if i<=trip.release:
            for k in ('gap_mm','velocity_mm_s'):
                trip.gap.near(before[k],after[k],1e-8)


def measures(rows, steps):
    """The hold uses a 200 ms mean, the first free impulse uses a single substep."""
    stop = trip.release
    for k in ('bottom_N','top_N','contact_N','density_N','layer_mm_s','water_N'):
        avg = trip.mean(rows,k,stop-12,stop)
        if k=='water_N':
            yield 'held_net_N',avg-trip.weight
        else:
            yield 'held_'+k,avg
    first = steps[0]
    yield 'first_net_mNs',1000*(first['water_Ns']-trip.weight*first['dt_s'])
    yield 'first_velocity_mm_s',first['velocity_mm_s']
    for i in [15,*range(trip.hz,trip.end-stop+1,trip.hz)]:
        yield f'shift_{i/trip.hz:g}s_mm',rows[stop+i]['shift_mm']


def paired(groups):
    values = {}
    for r in trip.radii:
        for path in trip.directions:
            key = r,path
            align(*(groups[d][0][key] for d in approaches))
            for d in approaches:
                data,steps = groups[d]
                values[d,r,path] = dict(measures(data[key],steps[key]))
    rows = []
    for r in trip.radii:
        for path in trip.directions:
            for k in values['down',r,path]:
                pairs = contrast(*(values[d,r,p][k] for p in (path,'still') for d in approaches))
                rows.append([r/10,path,k,*pairs])
    return trip.sink.table(['radius_mm','path','metric',*fields],rows)


def audit(folder):
    frozen = folder==archive
    groups = {'down':trip.audit(trip.archive),
              'up':trip.audit(folder,approach='up',archived=frozen)}
    result = paired(groups)
    dest = folder/'paired.csv'
    if frozen:
        assert dest.read_text(encoding='ascii')==result, dest
    else:
        dest.write_text(result,encoding='ascii',newline='')
    print('6 matched pairs verified against both controls')
    return groups


if __name__=='__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check',action='store_true',help='check local simulation files')
    mode.add_argument('--audit',action='store_true',help='verify committed tables')
    args = parser.parse_args()
    if not (args.check or args.audit):
        trip.simulate(runs,'up')
    audit(archive if args.audit else runs)
