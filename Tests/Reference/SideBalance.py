"""Kontrola přijatých toků přes hranice sloupce nad horní plochou MARIN."""
import argparse
import csv
import math
from pathlib import Path

from FootprintComparison import GRIDS, GROUPS, run
from SurfaceChecks import IMPACT, grid_density, series, wall_interval


def audit(path, end=2.):
    nx, ny, nz = grid_density(path)
    if nx != nz:
        raise ValueError(f'Jiné měřítko os X a Z v {path}')
    rows = ny//5
    data = [list(map(float, s[4:].split(','))) for s in
            path.with_suffix('.log').read_text(encoding='utf-8-sig').splitlines() if s.startswith('bok,')]
    if [r[0] for r in data] != [i/100 for i in range(round(100*end)+1)]:
        raise ValueError(f'Chybí časový interval v {path}')
    old = 0.
    for r in data:
        if len(r) != 8+rows or not all(map(math.isfinite, r)):
            raise ValueError(f'Neplatná řada v {path}')
        t, water, front, rear, out, back, impulse, error = r[:8]
        if min(water, out, back, impulse, error) < 0 or error >= 1e-11:
            raise ValueError(f'Chyba podkroku v {path} v {t} s')
        if abs(water-old-front+rear+out-back) > 1e-11:
            raise ValueError(f'Nesouhlasí bilance v {path} v {t} s')
        old = water
    lo, hi = IMPACT['P7']
    window = [r for r in data if lo < r[0] <= hi]
    with path.open(encoding='utf-8-sig') as src:
        p7 = math.fsum(float(r[9]) for r in list(csv.reader(src))[1:] if lo < float(r[0]) <= hi)
    sums = [math.fsum(r[i] for r in window) for i in range(2, 7)]
    return [math.ceil(.67*nx)/nx, math.floor(.83*nx)/nx, rows/ny,
            *sums, max(r[7] for r in data), p7], [
                ((j+.5)/ny, math.fsum(r[8+j] for r in window)) for j in range(rows)]


def wetting(path):
    """Rozdělit impuls podle pokrytí v přijatých podkrocích po případném opakování."""
    data = series(path, 2)
    log = path.with_suffix('.log').read_text(encoding='utf-8-sig')
    ticks = [list(map(float, s.split(',')[1:])) for s in log.splitlines() if s.startswith('smaceni,')]
    steps, = [int(s.split()[0].split('=')[1]) for s in log.splitlines() if s.startswith('steps=')]
    if len(ticks) != steps or any(len(t) != 5 for t in ticks) or any(len(r) != 28 for r in data):
        raise ValueError(f'Chybí podkroky P7 v {path}')
    lo, hi = IMPACT['P7']
    elapsed, impulse, raw = ([0., 0., 0.] for _ in range(3))
    k = 0
    last = 0.
    for row in data[1:]:
        begin = k
        while k < len(ticks) and ticks[k][1] <= row[0]:
            start, end, wet, value, before = ticks[k]
            if not (start == last < end and 0 <= wet <= 1.+1e-12 and
                    math.isfinite(value) and math.isfinite(before)):
                raise ValueError(f'Chybný podkrok P7 v {path}')
            if lo < end <= hi:
                # Pomocné skupiny. Žádné škálování tlaku ani změna časového okna.
                idx = 0 if wet < .01 else 1 if wet < .99 else 2
                elapsed[idx] += end-start
                impulse[idx] += value
                raw[idx] += before
            k += 1
            last = end
        if last != row[0] or any(abs(math.fsum(t[j] for t in ticks[begin:k])-row[q]) > 1e-8
                                 for j, q in ((3, 9), (4, 17))):
            raise ValueError(f'Nesouhlasí integrál P7 v {path} v {row[0]} s')
    if k != len(ticks) or abs(sum(elapsed)-(hi-lo)) > 1e-10:
        raise ValueError(f'Neúplné časové okno P7 v {path}')
    return [*elapsed, *impulse, *raw]


def check_rim(path, rim, nx):
    head = path.with_suffix('.log').read_text(encoding='utf-8-sig').splitlines()[0].split()
    actual = {s for s in head if s.startswith(('rim=', 'coarse_rim='))}
    if actual != ({'rim=1', f'coarse_rim={int(.16*nx < 5)}'} if rim else set()):
        raise ValueError(f'Jiné řešení nízké překážky v {path}')


def offsets(root, rim=False):
    """Zvlášť změna vzdálenosti od stavidla a posun sítě v Y. Bez hodnocení."""
    for n, hz in GRIDS['cube']:
        for mode, mm in (('offset-minus', -10), ('marin', 0), ('offset-plus', 10), ('phase', 0)):
            path = root/('cube' if mode == 'marin' else 'offset')/f'{mode}-{n}-{hz}.csv'
            check_rim(path, rim, n)
            log = path.with_suffix('.log').read_text(encoding='utf-8-sig')
            head = dict(item.split('=', 1) for item in log.splitlines()[0].split() if '=' in item)
            phase = .5 if mode == 'phase' else 0.
            if (float(head.get('posun_m', 0)) != mm/1000 or head.get('corners') != '1' or
                    float(head.get('faze_y', 0)) != phase or int(head['grid'].split('x')[1]) != n//2+2*phase or
                    abs(float(head['front_m'])-.83-mm/1000) > 1e-12 or
                    head['cells_per_m'] != f'{n},{n},{n}' or float(head['solid_m3']) != .01024):
                raise ValueError(f'Chybné umístění překážky v {path}')
            data = series(path, 2)
            if max(abs(r[5]/.671-1) for r in data) > 1e-6:
                raise ValueError(f'Změna objemu v {path}')
            p1 = wall_interval(data, 3, *IMPACT['P1'])[0]
            p7 = wall_interval(data, 4, *IMPACT['P7'])[0]
            trace = [list(map(float, s[4:].split(','))) for s in log.splitlines() if s.startswith('rez,')]
            if [r[0] for r in trace] != [r[0] for r in data]:
                raise ValueError(f'Neúplný řez v {path}')
            profile = [math.fsum(r[i] for r in trace if IMPACT['P7'][0] < r[0] <= IMPACT['P7'][1])
                       for i in (11, 13, 15, 17)]
            if abs(p7-profile[2]) > 1.e-7:
                raise ValueError(f'Jiný odečet P7 v {path}')
            # Součet koncových odečtů smáčení je orientační. Integrály
            # tlaku a kapek naproti tomu pocházejí ze všech podkroků.
            window = [r for r in data if IMPACT['P7'][0] < r[0] <= IMPACT['P7'][1]]
            sums = [math.fsum(r[i] for r in window) for i in (17, 27, 15)]
            yield [n, hz, mm, phase, .733+mm/1000, p1, *profile, sums[0], sums[1], 10*sums[2]]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, help='Výsledky marin se zapnutou volbou --sides')
    parser.add_argument('out', type=Path, help='Cíl tabulek')
    parser.add_argument('--pilot', action='store_true', help='Jen běhy po 1 ms v délce 1,4 s')
    parser.add_argument('--exe', type=Path, help='Spustit také posuny o 10 mm a o půl příčné buňky')
    parser.add_argument('--rim', action='store_true', help='Použít opravu nerozlišené horní hrany')
    args = parser.parse_args()
    if args.exe and args.pilot:
        parser.error('Posuny vyžadují celou řadu s hranami')
    if args.exe:
        for n, hz in GRIDS['cube']:
            for mode in ('offset-minus', 'offset-plus', 'phase'):
                path = args.folder/'offset'/f'{mode}-{n}-{hz}.csv'
                run(args.exe.resolve(), ('cube', n, hz, 'koruna' if args.rim else 'rohy', path), mode)
    balance, strips, contact = [], [], []
    for group, grids in GRIDS.items():
        for n, hz in grids:
            if args.pilot and hz != 1000:
                continue
            path = args.folder/group/f'marin-{n}-{hz}.csv'
            x = max(n, 32) if group != 'cube' else n
            check_rim(path, args.rim, x)
            if grid_density(path) != (x, n, x):
                raise ValueError(f'Jiná síť v {path}')
            totals, profile = audit(path, 1.4 if args.pilot else 2.)
            key = [GROUPS[group], x, n, hz]
            balance.append(key+totals)
            strips.extend(key+list(pair) for pair in profile)
            if group == 'cube' and not args.pilot:
                contact.append(key+wetting(path))
    args.out.mkdir(exist_ok=True, parents=True)
    if contact:
        with (args.out/'smaceni.csv').open('w', encoding='utf-8', newline='') as stream:
            writer = csv.writer(stream, lineterminator='\n')
            writer.writerow(['rada', 'nXZ', 'nY', 'Hz'] + [
                f'{name}_{group}_{unit}' for name, unit in (('cas', 's'), ('P7', 'Pas'), ('bez_vazeni', 'Pas'))
                for group in ('pod_1pct', '1_az_99pct', 'od_99pct')])
            for row in contact:
                writer.writerow([format(v, '.12g') if isinstance(v, float) else v for v in row])
    if not args.pilot and (args.folder/'offset').is_dir():
        with (args.out/'posun.csv').open('w', encoding='utf-8', newline='') as stream:
            writer = csv.writer(stream, lineterminator='\n')
            writer.writerow(('n,Hz,posun_X_mm,faze_Y_bunky,x7_m,P1_Pas,P5_Pas,P6_Pas,P7_Pas,P8_Pas,'
                             'P7_bez_vazeni_Pas,P7_kapky_Pas,odhad_smaceni_ms').split(','))
            for row in offsets(args.folder, args.rim):
                writer.writerow([format(v, '.12g') if isinstance(v, float) else v for v in row])
    for name, rows, header in (
            ('bilance', balance, 'x_od_m,x_do_m,y_do_m,pritok_celo_m3,odtok_zadni_m3,'
             'odtok_bok_m3,navrat_bok_m3,odchozi_bok_Ns,max_chyba_m3,P7_Pas'),
            ('prurez', strips, 'y_m,impuls_Pas')):
        with (args.out/(name+'.csv')).open('w', encoding='utf-8', newline='') as stream:
            writer = csv.writer(stream, lineterminator='\n')
            writer.writerow(('rada,nXZ,nY,Hz,'+header).split(','))
            for row in rows:
                writer.writerow([format(v, '.12g') if isinstance(v, float) else v for v in row])


if __name__ == '__main__':
    main()
