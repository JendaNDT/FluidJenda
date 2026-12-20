"""Reproduce the v68 diagnostics from SurfaceLab CSV and SPHERIC case 2 v1.1."""
import argparse
import bisect
import csv
import hashlib
import math
from pathlib import Path
import statistics
import zipfile

ARCHIVE = 'a2ad06e367f61c70351f3d66a8dc5041b53972e3a3aecebde0e06efdd62bf6d1'
# Fixed before the first simulation. Times in seconds, origin as supplied.
WINDOWS = {'P1': (.30, .65), 'P7': (.40, .90)}
# Defined in the original v68 report, before changing the wall estimator.
IMPACT = {'P1': WINDOWS['P1'], 'P7': (.90, 1.40)}


def grid_density(path):
    """Skutečné dělení X, Y, Z z protokolu. Starší běhy používaly krychle."""
    n=int(path.stem.split('-')[1])
    log=path.with_suffix('.log')
    runs=path.parent/'runs.txt'
    if log.exists():
        record=log.read_text(encoding='utf-8-sig')
    elif runs.exists():
        block=runs.read_text(encoding='utf-8-sig').partition(path.name+'   SurfaceLab ')[2]
        record=block.split('\n\n',1)[0]
    else:
        record=''
    for token in record.split():
        if token.startswith('cells_per_m='):
            dims=tuple(map(int,token.split('=')[1].split(',')))
            if len(dims)!=3 or dims[1]!=n or dims[0]!=dims[2] or not 0<n<=dims[0]<=2*n:
                raise ValueError(f'Nesouhlasí síť v {path}')
            return dims
    if '--crest' in record:
        raise ValueError(f'Chybí skutečné rozlišení v {path}')
    return n,n,n


def rows(path):
    with path.open(encoding='utf-8-sig', newline='') as stream:
        values = [[float(x) for x in row] for row in list(csv.reader(stream))[1:]]
    if not values or not all(math.isfinite(x) for row in values for x in row):
        raise ValueError(f'No finite data in {path}')
    return values


def series(path, end):
    data = rows(path)
    rate = 500 if path.name.startswith('fall-') else 1000 if path.name.startswith('sensor-') else 100
    if len(data) != round(end*rate)+1 or any(row[0] != i/rate for i,row in enumerate(data)):
        raise ValueError(f'Incomplete time series in {path}')
    return data


def sample(data, t, k):
    j = bisect.bisect_left(data, t, key=lambda row: row[0])
    if not j or j == len(data):
        return data[0 if not j else -1][k]
    a, b = data[j-1:j+1]
    return a[k] + (b[k]-a[k]) * (t-a[0])/(b[0]-a[0])


def integral(data, k, lo, hi):
    samples = [(lo, sample(data, lo, k))]
    samples.extend((row[0], row[k]) for row in data if lo < row[0] < hi)
    samples.append((hi, sample(data, hi, k)))
    return math.fsum(.5*(a+b)*(u-t) for (t,a),(u,b) in zip(samples,samples[1:]))


def rms(a, b, k):
    return math.sqrt(statistics.mean((sample(a, row[0], k)-row[k])**2 for row in b))


def arrival(data, k):
    for a,b in zip(data,data[1:]):
        if a[k] < .01 <= b[k]:
            return a[0] + (.01-a[k])*(b[0]-a[0])/(b[k]-a[k])
    raise ValueError('Gauge never reached 1 cm')


def experiment(archive):
    import xlrd
    if hashlib.sha256(archive.read_bytes()).hexdigest() != ARCHIVE:
        raise ValueError('SPHERIC archive differs from the measured release')
    with zipfile.ZipFile(archive) as z:
        book = xlrd.open_workbook(file_contents=z.read('test_case_2_exp_data.xls'))
    sheet = book.sheet_by_name('Experimental_data')
    indices = [sheet.row_values(0).index(x) for x in ('Time (s)','H2 (m)','H4 (m)','P1 (Pa)','P7 (Pa)')]
    return [[sheet.cell_value(i,k) for k in indices] for i in range(1, sheet.nrows)]


def wall_interval(data, k, lo, hi):
    """Each record holds the integral and maximum over (previous_t, t]."""
    times = {row[0] for row in data}
    if lo not in times or hi not in times:
        raise ValueError('Impulse interval must align with the saved time boundaries')
    window = [row for row in data if lo < row[0] <= hi]
    return (math.fsum(r[k+5] for r in window), max(r[k+7] for r in window),
            math.fsum(r[k+13] for r in window))


def pulse_stats(data, k, lo, hi, measured=False):
    """Peak 10 ms mean pressure and end of the first bin reaching half the signed impulse."""
    bins = []
    for i in range(round(100*lo)+1, round(100*hi)+1):
        a, b = (i-1)/100, i/100
        amount = integral(data,k,a,b) if measured else wall_interval(data,k,a,b)[0]
        bins.append((b, amount))
    total = math.fsum(value for _,value in bins)
    half = None
    running = 0.
    for t,value in bins:
        running += value
        if total > 0 and running >= total/2:
            half = t
            break
    return 100*max(value for _,value in bins), half


def marin(archive, paths, impact=False):
    raw = experiment(archive)
    ref = [r for r in raw if 0 <= r[0] <= 2]
    print(f'MARIN samples={len(raw)} used={len(ref)} first={ref[0][0]} last={ref[-1][0]}')
    ok = True
    for path in paths:
        sim = series(path, 2)
        errors = [rms(sim,ref,k) for k in (1,2)]
        print(path.name, 'RMS H2 H4 (m)', *errors)
        volume = sim[0][5]
        passed = max(errors) <= .03 and all(abs(r[5]/volume-1)<=1e-6 for r in sim)
        if len(sim[0]) not in (8,18,24,27,28) or any(len(r)!=len(sim[0]) for r in sim):
            raise ValueError(f'Inconsistent pressure records in {path}')
        detailed=len(sim[0])>=18
        if len(sim[0])==28 and (sim[0][27] or any(r[27]<0 for r in sim)):
            raise ValueError(f'Neplatný impuls dopadu kapek v {path}')
        if len(sim[0])>=27:
            for gap,trace,base in (r[24:27] for r in sim):
                if not (gap>=-1 and gap.is_integer() and trace>=0 and 0<=base<=1 and
                        (gap==0)==(base>=.1) and (gap!=0 or trace==0)):
                    raise ValueError(f'Neplatná vzduchová mezera v {path}')
        if len(sim[0])>=24:
            print('Max pockets, max abs gauge (Pa)', *sim[-1][22:24])
            passed &= all(a[22]<=b[22] and a[23]<=b[23] for a,b in zip(sim,sim[1:]))
        if impact and not detailed:
            raise ValueError('Impact check requires substep impulse data')
        if detailed:
            passed &= all(0<=r[k]<=1+1e-12 for r in sim for k in (14,15))
        for k,(sensor,(lo,hi)) in enumerate((IMPACT if impact else WINDOWS).items(),3):
            observed = integral(raw,k,lo,hi)
            if detailed:
                predicted,peak,raw_impulse=wall_interval(sim,k,lo,hi)
                if len(sim[0])>=24:
                    gas,film=(math.fsum(r[k+j] for r in sim if lo<r[0]<=hi) for j in (15,17))
                    if k==4 and len(sim[0])==28:
                        drop=math.fsum(r[27] for r in sim if lo<r[0]<=hi)
                        print(sensor,'přímo, film, vzduch, kapky (Pa s)',predicted-film-gas-drop,film,gas,drop)
                    else:
                        print(sensor,'direct film cavity (Pa s)',predicted-film-gas,film,gas)
                print(sensor, 'unweighted impulse', raw_impulse)
                print(sensor, 'max 10ms mean (Pa) and half impulse (s), measured simulated',
                      pulse_stats(raw,k,lo,hi,True),pulse_stats(sim,k,lo,hi))
            else:
                predicted = integral(sim,k,lo,hi)
                peak = max(r[k] for r in sim if lo<=r[0]<=hi)
            error = abs(predicted/observed-1)
            passed &= error <= .15
            print(sensor, 'measured simulated (Pa s), relative error', observed, predicted, error)
            ref_peak=max(r[k] for r in raw if lo<=r[0]<=hi)
            print(sensor,lo,hi,'peak (Pa)',ref_peak,peak,'relative',abs(peak/ref_peak-1))
        lo,hi=(WINDOWS if impact else IMPACT)['P7']
        observed=integral(raw,4,lo,hi)
        predicted=wall_interval(sim,4,lo,hi)[0] if detailed else integral(sim,4,lo,hi)
        print('P7 other window',lo,hi,observed,predicted,abs(predicted/observed-1))
        print('MARIN', 'impact' if impact else 'original', 'PASS' if passed else 'FAIL')
        ok &= passed
    return ok


def synthetic(root):
    ok = True
    for hz in (500,1000):
        for mode in ('translate','rotate'):
            shape = [rows(root/f'{mode}-{n}-{hz}.csv')[0] for n in (20,40,80)]
            print(mode,hz,'L1',*(v[2] for v in shape))
            if all(len(v)==6 for v in shape):
                ok &= all(0<=v[2]<=v[5]<=1e-10 for v in shape)
            else:
                ok &= shape[0][2] > shape[1][2] > shape[2][2]
            ok &= all(v[3]<=1 and v[4]<=9e-6 for v in shape)
    for hz in (4000,8000):
        for n in (20,40,80):
            fall = series(root/f'fall-{n}-{hz}.csv',.33)
            contact = next(row[0] for row in fall if row[9]>0)
            flight = next(row[0] for row in fall if row[2]<=.25)
            err = max(abs(row[2]-row[3]) for row in fall if row[0]<=contact)
            print('fall', n,hz,contact,flight,err)
            ok &= all(abs(t*math.sqrt(9.81)-1)<=.05 for t in (contact,flight))
            ok &= err<=1/n and any(r[5]==2 and r[4]>1/n for r in fall)
    for mode in ('translate','rotate'):
        extended=len(rows(root/f'{mode}-20-500.csv')[0])==6
        for n in ((20,40,80) if extended else (20,)):
            for hz in ((500,1000) if extended else (500,)):
                stress=rows(root/f'{mode}-60-{n}-{hz}.csv')[0]
                print(mode,n,hz,'60 s mass error (kg)',stress[4],'L1',stress[2])
                ok &= stress[:2]==[n,hz] and 0<=stress[4]<=9e-6
                if extended:
                    ok &= len(stress)==6 and 0<=stress[2]<=stress[5]<=1e-10 and stress[3]<=1
    for n in (20,40):
        sections = rows(root/f'jet-{n}-1000.csv')
        times = []
        for t in sorted(set(r[0] for r in sections)):
            section = [r for r in sections if r[0]==t]
            air = next((i for i,r in enumerate(section) if r[4]<.01),len(section))
            if section[0][4]>.9 and any(r[4]>.5 and r[6]<-.1 for r in section[air:]):
                times.append(t)
        print('jet',n,'separated at',times)
        ok &= bool(times) and len(sections)==7*n and all(0<=r[4]<=1 for r in sections)
    for hz in (2000,4000,8000):
        data = [series(root/f'channel-{n}-{hz}.csv',1.15) for n in (20,40,80)]
        for k in (1,2):
            times = [arrival(d,k) for d in data]
            error = abs(times[1]/times[2]-1)
            height = rms(data[1],data[2],k)
            print('channel',hz,k,*times,'relative',error,'RMS',height)
            ok &= error<=.05 and height<=.02
        ok &= all(abs(r[5]-.25)<=2.5e-7 for d in data for r in d)
    full=series(root/'full-20-2000.csv',1.15)
    reduced=series(root/'channel-20-2000.csv',1.15)
    symmetry=max(abs(a[k]-b[k]) for a,b in zip(full,reduced) for k in (1,2))
    print('full-width check',symmetry)
    ok &= symmetry<1e-6
    for variant in ('full-10','full-16','full-20','pbf-10','pbf-20'):
        test = series(root/f'{variant}-1000.csv',1.15)
        ok &= all(abs(r[5]-.25)<=2.5e-7 for r in test)
        print(variant, 'RMS vs fine VOF', *(rms(test,data[2],k) for k in (1,2)))
    print('Synthetic', 'PASS' if ok else 'FAIL')
    return ok


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--synthetic',type=Path)
    parser.add_argument('--archive',type=Path)
    parser.add_argument('--impact',action='store_true',help='Use the later P7 impact window and substep integrals')
    parser.add_argument('marin_runs',nargs='*',type=Path)
    args=parser.parse_args()
    if (args.impact and not args.archive) or bool(args.archive)!=bool(args.marin_runs) or not (args.archive or args.synthetic):
        parser.error('Supply --synthetic DIR or --archive ZIP and at least one MARIN CSV')
    accepted = not args.synthetic or synthetic(args.synthetic)
    if args.archive:
        accepted &= marin(args.archive,args.marin_runs,args.impact)
    raise SystemExit(0 if accepted else 1)
