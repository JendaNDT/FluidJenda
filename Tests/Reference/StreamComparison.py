"""v68 · Oddělení času výpočtu od záznamu a rozložení zatížení nad hranou."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import csv
import math
from pathlib import Path
import sys

from FootprintComparison import GRIDS, GROUPS, evaluate, plot, run
from JetComparison import observed
from SurfaceChecks import IMPACT, experiment, integral, series, wall_interval
from WallSampling import compare_clock, compare_sections, schedule

HEADER = ('rada,nXZ,nY,Hz,varianta,objem_m3,rel_zmena,H2_rms_m,H4_rms_m,P1_Pas,'
          'P7_pred_Pas,P7_do_120_Pas,P7_od_120_Pas,P5_Pas,P6_Pas,P7_Pas,P8_Pas,'
          'P7_kapky_Pas,x_sestup_m,nastup_s,chyba_P7_pct,P7_ok,naraz_ok,D05_ok,'
          'x5_m,x6_m,x7_m,x8_m,x_zatizeni_m,odchylka_x_mm,chyba_profilu_Pas,'
          'smaceni5_s,smaceni6_s,smaceni7_s,smaceni8_s,'
          'nastup_mokra_cast7,nastup_I7_Pas,nastup_film7_Pas,nastup_plyn7_Pas,nastup_kapky7_Pas').split(',')


def centre(x, impulses):
    weights = [max(0., p) for p in impulses]
    if not sum(weights):
        raise ValueError('Žádný kladný impuls na horní ploše')
    return math.fsum(a*b for a, b in zip(x, weights))/math.fsum(weights)


def geometry(path, row, measured, reference_x):
    log = path.with_suffix('.log').read_text(encoding='utf-8-sig').splitlines()
    positions, = [s.split('probes_x=')[1] for s in log if 'probes_x=' in s]
    x5, x6, x8 = map(float, positions.rstrip(',').split(','))
    x = [x5, x6, .733, x8]
    trace = [list(map(float, s[4:].split(','))) for s in log if s.startswith('rez,')]
    # První kontakt a zatížení nemusí přijít současně. Desetina smáčené
    # plochy je pouze diagnostický práh, do rozhodnutí o přesnosti nevstupuje.
    wet = [next((r[0] for r in trace if r[k] >= .1), None) for k in (12, 14, 16, 18)]
    location = centre(x, row[13:17])
    profile = math.fsum(abs(a-b) for a, b in zip(row[13:17], measured))/4
    # Rozklad celého prvního silného intervalu. Smáčení je poslední
    # odečet v něm, dlouhý interval může obsahovat i krátké kontakty.
    onset = [None]*5
    if row[19] is not None:
        sample = next(r for r in series(path, 2) if r[0] == row[19])
        onset = [sample[k] for k in (15, 9, 21, 19, 27)]
    return row + x + [location, 1000*(location-reference_x), profile] + wet + onset


def clock(variant, hz, slow, fast, threshold):
    logs = [p.with_suffix('.log').read_text(encoding='utf-8-sig') for p in (slow, fast)]
    for path, log in zip((slow, fast), logs):
        tags = {s for s in log.splitlines()[0].split() if s.startswith(('rim=', 'coarse_rim='))}
        if tags != ({'rim=1', 'coarse_rim=0'} if variant == 'koruna' else set()):
            raise ValueError(f'Jiné řešení nízké překážky v {path}')
    if schedule(logs[0]) != schedule(logs[1]):
        raise ValueError(f'Jiné kroky nebo statistiky při změně záznamu v {fast}')
    compare_sections(*logs)
    fields = dict(pair.split('=') for pair in schedule(logs[0]).split())
    runs = [series(p, 2) for p in (slow, fast)]
    delta = compare_clock(*runs)
    impulses = [wall_interval(r, 4, *IMPACT['P7'])[0] for r in runs]
    onset = next((r for r in runs[0] if IMPACT['P7'][0] < r[0] <= IMPACT['P7'][1]
                  and r[9] >= threshold), None)
    wet = next((r[0] for r in runs[1] if r[15] >= .1), None)
    contact = [None]*5
    if onset is not None:
        end = round(1000*onset[0])
        contact = [onset[0], max(r[15] for r in runs[1][end-9:end+1]), onset[9], onset[21], onset[19]]
    return [variant, hz, fields['steps'], fields['retries'], *impulses, delta, wet, *contact]


def onset_order(raw, matrix, results):
    """Stejné prahy v měření a výpočtu. Chybějící nástup zůstává prázdný."""
    lo, hi = IMPACT['P7']
    ends = range(round(lo*100)+1, round(hi*100)+1)
    series_by_probe = [[integral(raw, k, (i-1)/100, i/100) for i in ends] for k in range(1, 5)]
    levels = [.1*max(values) for values in series_by_probe]
    reference = [next(i/100 for i, value in zip(ends, values) if value >= level)
                 for values, level in zip(series_by_probe, levels)]
    yield [None, None, None, None, 'měření'] + reference
    for case, row in zip(matrix, results):
        log = case[-1].with_suffix('.log').read_text(encoding='utf-8-sig')
        trace = [list(map(float, s[4:].split(','))) for s in log.splitlines() if s.startswith('rez,')]
        samples = [r for r in trace if lo < r[0] <= hi]
        if [r[0] for r in samples] != [i/100 for i in ends]:
            raise ValueError(f'Neúplné časování sond v {case[-1]}')
        times = [next((r[0] for r in samples if r[k] >= level), None)
                 for k, level in zip((11, 13, 15, 17), levels)]
        if times[2] != row[19]:
            raise ValueError(f'Nástup P7 v řezu neodpovídá hlavnímu záznamu v {case[-1]}')
        yield row[:5] + times


def approach(case, row, measured_start):
    """Stav v čase prvního výrazného impulzu v experimentu, bez posunu hodin."""
    path = case[-1]
    log = path.with_suffix('.log').read_text(encoding='utf-8-sig')
    columns = [list(map(float, s[4:].split(','))) for s in log.splitlines() if s.startswith('rez,')]
    record, = [r for r in columns if r[0] == measured_start]
    # Střed první buňky s alespoň 10 % vody vymezuje jen interval výšek.
    # Pole 0 znamená, že v řezu nad překážkou taková voda není.
    half = .5/row[1]
    interval = [max(.16, record[6]-half), record[6]+half, record[7], record[8]] if record[6] else [None]*4
    return row[:5]+[measured_start, record[15], record[16]]+interval


def save(path, header, rows):
    with path.open('w', encoding='utf-8', newline='') as out:
        writer = csv.writer(out, lineterminator='\n')
        writer.writerow(header)
        for row in rows:
            if len(row) != len(header):
                raise ValueError('Nesouhlasí počet sloupců')
            writer.writerow([format(v, '.12g') if isinstance(v, float) else v for v in row])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='Pracovní složka')
    parser.add_argument('archive', type=Path, help='Původní archiv spheric.zip')
    parser.add_argument('output', type=Path, help='Cíl obou souhrnných tabulek')
    parser.add_argument('--exe', type=Path, help='Spustit obě řady znovu')
    options = parser.add_mutually_exclusive_group()
    options.add_argument('--contact', action='store_true',
                        help='Porovnat s kontaktem listu místo pokusné ztráty nad hranou')
    options.add_argument('--momentum', action='store_true',
                         help='Porovnat kontakt listu bez opravy hybnosti a s ní')
    options.add_argument('--corners', action='store_true',
                         help='Porovnat přenos tlaku u hran se stejnou simulací bez této úpravy')
    options.add_argument('--rim', action='store_true',
                         help='Porovnat s korekcí přenosu u nízké překážky na téže síti')
    parser.add_argument('--jobs', type=int, default=1, help='Počet současných výpočtů')
    args = parser.parse_args()
    ref = [r for r in experiment(args.archive) if 0 <= r[0] <= 2]
    threshold = .1*max(integral(ref, 4, (i-1)/100, i/100) for i in range(91, 141))
    raw = observed(args.archive)
    measured = [integral(raw, k, *IMPACT['P7']) for k in range(1, 5)]
    reference_x = centre([.806, .769, .733, .696], measured)
    print('Měření P5–P8', *measured, 'poloha v m', reference_x)
    tasks, clocks = [], []
    test, folder = ('kontakt', 'contact') if args.contact else ('hrana', 'edge')
    base = ('kapky', 'baseline')
    if args.momentum:
        base = ('kontakt', 'contact')
        test, folder = 'hybnost', 'stream'
    if args.corners:
        base = ('hybnost', 'stream')
        test, folder = 'rohy', 'corners'
    if args.rim:
        base = ('rohy', 'corners')
        test, folder = 'koruna', 'rim'
    for group, grids in GRIDS.items():
        for n, hz in grids:
            for variant, name in (base, (test, folder)):
                root = args.directory/name
                path = root/group/f'marin-{n}-{hz}.csv'
                tasks.append(((group, n, hz, variant, path), 'marin'))
                if group == 'main' and n == 20:
                    sensor = root/'clock'/f'sensor-{n}-{hz}.csv'
                    tasks.append(((group, n, hz, variant, sensor), 'sensor'))
                    clocks.append((variant, hz, path, sensor))
    if args.exe:
        with ThreadPoolExecutor(args.jobs) as pool:
            list(pool.map(lambda task: run(args.exe.resolve(), *task), tasks))
    records = [clock(*spec, threshold) for spec in clocks]
    matrix = [case for case, mode in tasks if mode == 'marin']
    results = [geometry(case[-1], evaluate(case, ref, threshold), measured, reference_x) for case in matrix]
    args.output.mkdir(parents=True, exist_ok=True)
    save(args.output/'casovani.csv', ['varianta', 'Hz', 'kroky', 'opakovani', 'P7_10ms_Pas',
                                      'P7_1ms_Pas', 'max_rozdil_integralu_Pas', 'smaceni7_1ms_s',
                                      'nastup_s', 'nastup_max_mokra_cast7_1ms', 'nastup_I7_Pas',
                                      'nastup_film7_Pas', 'nastup_plyn7_Pas'], records)
    save(args.output/'porovnani.csv', HEADER, results)
    if args.contact or args.momentum or args.corners or args.rim:
        start = next(i/100 for i in range(91, 141) if integral(ref, 4, (i-1)/100, i/100) >= threshold)
        order = list(onset_order(raw, matrix, results))
        if order[0][7] != start:
            raise ValueError('Nesouhlasí nástup P7 v obou zdrojích měření')
        save(args.output/'poradi.csv', HEADER[:5]+[f'nastup_P{k}_s' for k in range(5, 9)], order)
        save(args.output/'prichod.csv', HEADER[:5]+['cas_s', 'I7_Pas', 'mokra_cast7',
             'bunka_z_min_m', 'bunka_z_max_m', 'rychlost_x_m_s', 'rychlost_z_m_s'],
             [approach(case, row, start) for case, row in zip(matrix, results)])
    note = ('Druhá simulace počítá dosednutí spodního rozhraní a vynechává odhad přes suchou část.'
            if args.contact else 'Druhá simulace přidává místní ztrátu rychlosti nad hranou.')
    names = ['Měření', 'Kapky', '+ kontakt listu' if args.contact else '+ ztráta na hraně']
    note = 'Kapky označují dosavadní výpočet. '+note
    if args.momentum:
        names = ['Měření', 'Kontakt', '+ hybnost']
        note = 'Oba výpočty používají kontakt listu. Druhý počítá tlakový impuls podle hmotnosti vody.'
    if args.corners:
        names = ['Měření', 'Hybnost', '+ rohy']
        note = 'Obě řady přenášejí hybnost listu. Druhá navíc rozděluje hmotnost podle průřezů u hran.'
    if args.rim:
        names = ['Měření', 'Rohy', '+ koruna']
        note = 'Druhá řada přidává korekci při méně než pěti buňkách na výšku překážky. Dělení sítě zůstává stejné.'
    plot(args.output/'porovnani.html', args.archive, matrix, results, names=names, note=note)
    for variant in (base[0], test):
        for group in GROUPS.values():
            sub = [r for r in results if r[0] == group and r[4] == variant]
            print(variant, group, 'P7', sum(r[21] for r in sub), '/', len(sub),
                  'náraz', sum(r[22] for r in sub), 'D05', sum(r[23] for r in sub))
    return 0 if all(r[22] and r[23] for r in results if r[4] == test) else 1


if __name__ == '__main__':
    sys.exit(main())
