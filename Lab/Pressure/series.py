"""E05 measured wall reactions, fluid below the base, and guided filling."""
import argparse
import csv
import io
import math
from pathlib import Path
from statistics import fmean
import subprocess
import sys
import tempfile

repo = Path(__file__).resolve().parents[2]
build = repo/'build/pressure'
runs = build/'series'
archive = repo/'docs/protokoly/tlak'
modes = ('kernel', 'half', 'contact')
# experiment, exterior, spacing (mm), fixed bottom (mm) or dose (ml), lateral shift (half-spacings)
cases = {f'{mode}-{mm}-{z}-{shift}': ('probe', mode, mm, z, shift)
         for mode in modes for mm in (10, 15) for z, shift in [(40, 0), (45, 0), (50, 0), (55, 0), (45, 1)]}
cases.update({f'drain-{mode}-{mm}': ('drain', mode, mm, mm, 0) for mode in modes for mm in (10, 15)})
cases.update({f'fill-{mode}-{mm}-{dose}': ('fill', mode, mm, dose, 0)
              for mode in modes for mm, dose in ((10, 540), (15, 540), (15, 756))})


def measure():
    runs.mkdir(exist_ok=True, parents=True)
    obj = repo/'build/core'
    subprocess.run(['cmake', '-S', repo, '-B', obj, '-DCMAKE_BUILD_TYPE=Release'], check=True)
    subprocess.run(['cmake', '--build', obj, '--config', 'Release', '--parallel', '2',
                    '--target', 'PressureProbe', 'FillRuns'], check=True)
    for name, (kind, mode, mm, target, shift) in cases.items():
        exe = 'FillRuns' if kind == 'fill' else 'PressureProbe'
        exe += '.exe' if sys.platform == 'win32' else ''
        path = next(p/exe for p in (obj/'Release', obj) if (p/exe).is_file())
        params = (mm, target, 180, 480, mode) if kind == 'fill' else (mm, target, shift, mode)
        subprocess.run([path, runs/(name+'.csv'), *map(str, params)], check=True)


def read(folder, name):
    with (folder/(name+'.csv')).open(encoding='ascii') as f:
        return [{k: float(v) for k, v in row.items()} for row in csv.DictReader(f)]


def audit(folder):
    stream = io.StringIO()
    out = csv.writer(stream, lineterminator='\n')
    out.writerow('case,kind,mode,spacing_mm,base_end_mm,inside_end_ml,below_end_ml,mean_N,'
                 'reference_N,error_N,mean_density_N,mean_contact_N'.split(','))
    errors = {(mm, m): [] for mm in (10, 15) for m in modes}
    count = 0
    for name, (kind, mode, mm, target, shift) in cases.items():
        rows = read(folder, name)
        end = 60 if kind == 'probe' else 90 if kind == 'drain' else 90+target//3
        assert len(rows) == end+1, (name, len(rows))
        count += len(rows)
        unit = mm**3/1000
        for i, r in enumerate(rows):
            def near(a, b, tol=1e-6):
                assert abs(a-b) <= tol, (name, i, a, b)

            assert all(map(math.isfinite, r.values())), (name, i)
            near(r['time_s'], i/60)
            inside = r['inside_ml']
            near(inside/unit, round(inside/unit))
            assert inside >= 0
            if kind == 'fill':
                d = r['delivered_ml']
                near(r['particles']*unit, 9342+d)
                near(d+r['pending_ml'], min(target, max(0, i/60-.5)*180))
                near(inside, r['from_feed_ml']+r['from_bath_ml'])
                assert 0 <= r['from_feed_ml'] <= d+1e-6 and r['from_bath_ml'] >= 0
                near(r['reserve_g'], 425-inside)
                angle = math.radians(r['angle_deg'])
                near(r['low_mm'], r['base_mm']+90*math.cos(angle)-75*abs(math.sin(angle)))
                assert r['base_mm']-75*abs(math.sin(angle)) >= mm-1e-6
            else:
                t = min(1, i/(24 if kind == 'probe' else 60))
                fraction = t*t*(3-2*t)
                near(r['base_mm'], 60+(target-60)*fraction)
                near(r['shift_mm'], shift*mm*.5*fraction)
                near(r['volume_ml'], 9342)
                near(r['force_N'], r['density_N']+r['contact_N'])
                below = r['below_ml']
                assert 0 <= below <= 9342-inside and r['rms_m_s'] >= 0
                near(below/unit, round(below/unit))
                if not i:
                    near(below, 1350)
                if kind == 'probe':
                    near(inside, 0)
                    # Reference in mm and ml, independent of the C++ SI evaluation.
                    draft = r['reference_N']/(.00981*22.5)
                    near(89.1*(draft+r['base_mm'])-22.5*draft, 9342)
                    if mode == 'contact':
                        near(r['density_N'], 0)
                else:
                    near(r['reference_N'], 0)

        def mean(field):
            return fmean(v[field] for v in rows[-18:])

        force = mean('water_N' if kind == 'fill' else 'force_N')
        if kind == 'probe':
            error = force-r['reference_N']
            errors[mm, mode].append(abs(error))
        if kind == 'drain':
            assert 0 < below < 1350 and inside > 0
        if kind == 'fill':
            near(r['delivered_ml'], target)
        result = [name, kind, mode, mm, r['base_mm'], inside, r.get('below_ml', ''), force,
                  r['reference_N'] if kind == 'probe' else '', error if kind == 'probe' else '',
                  mean('density_N') if kind != 'fill' else '', mean('contact_N') if kind != 'fill' else '']
        out.writerow([round(x, 6) if isinstance(x, float) else x for x in result])
    for mm in (10, 15):
        mae = {m: fmean(errors[mm, m]) for m in modes}
        print(mm, 'mm | mean absolute force error (N)', {m: round(v, 4) for m, v in mae.items()})
        assert mae['half'] < mae['kernel'], mae
    print(len(cases), 'cases,', count, 'samples checked')
    return stream.getvalue()


def compare_probe(executable):
    """Run the actual solver under CTest, independent of stored CSVs."""
    with tempfile.TemporaryDirectory() as folder:
        errors = {}
        for mode in ('kernel', 'half'):
            path = Path(folder)/(mode+'.csv')
            subprocess.run([executable, path, '15', '50', '0', mode], check=True)
            rows = read(Path(folder), mode)
            assert len(rows) == 61
            assert all(r['inside_ml'] == 0 and r['volume_ml'] == 9342 for r in rows)
            # Hydrostatic draft computed directly from tank and shell areas.
            reference = .00981*22.5*(9342-89.1*50)/(89.1-22.5)
            errors[mode] = abs(fmean(r['force_N'] for r in rows[-18:])-reference)
        print('Absolute error (N)', errors)
        assert errors['half'] < 1 and errors['half'] < errors['kernel']


if __name__ == '__main__':
    args = argparse.ArgumentParser(description=__doc__)
    mode = args.add_mutually_exclusive_group()
    mode.add_argument('--audit', action='store_true', help='check the committed CSV archive')
    mode.add_argument('--probe', type=Path, help='run a fresh pair with PressureProbe')
    mode.add_argument('--check', action='store_true', help='summarize existing local runs')
    options = args.parse_args()
    if not __debug__:
        args.error('assertions must be enabled')
    if options.probe:
        compare_probe(options.probe.resolve())
    elif options.audit:
        assert audit(archive) == (archive/'summary.csv').read_text(encoding='ascii')
    else:
        if not options.check:
            measure()
        (runs/'summary.csv').write_text(audit(runs), encoding='ascii')
