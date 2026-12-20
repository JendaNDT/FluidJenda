"""v68 · Dva podélné řezy a sestup rozlišené vody nad horní plochou."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import math
from pathlib import Path
import subprocess

from FootprintComparison import switches
from StreamComparison import save


def evaluate(root, exe, spec):
    y, variant, folder = spec
    path = root/'branches'/folder/f'marin-{y}-1000.csv'
    flags = ['--spray', '--cut', '--deposit', '--plume', '--flight', '--track', '--compact',
             '--crest', '--branches'] + [k for k, v in switches(variant).items() if v]
    if exe:
        path.parent.mkdir(exist_ok=True, parents=True)
        with path.open('wb') as out, path.with_suffix('.log').open('wb') as log:
            subprocess.run([exe, 'marin', str(y), '1000', '140', *flags], stdout=out, stderr=log, check=True)
    data = path.read_bytes().splitlines()
    ref = root/folder/'mid'/path.name
    if len(data) != 142 or data != ref.read_bytes().splitlines()[:142]:
        raise ValueError(f'Jiné stavy, tlaky nebo časování při sledování větve v {path}')
    log = path.with_suffix('.log').read_text(encoding='utf-8-sig')
    rows = [list(map(float, s[5:].split(','))) for s in log.splitlines() if s.startswith('list,')]
    if len(rows) != 141 or ('momentum=1' in log.split()) != (folder == 'stream'):
        raise ValueError(f'Nesouhlasí varianta nebo počet řezů v {path}')
    for tick, r in enumerate(rows):
        if (len(r) != 18 or r[0] != tick/100 or not all(map(math.isfinite, r))
                or (r[1], r[2], r[8]) != (6/32, 27/32, 23/32)
                or min(r[k] for k in (3, 7, 9, 13, 14, 17)) < 0
                or max(r[5], r[11], r[16]) > 0
                or not .67*r[14]-1e-10 <= r[15] <= .83*r[14]+1e-10):
            raise ValueError(f'Neplatná geometrie nebo tok v {path}, řádek {tick}')
    result = []
    # Stejné obdélníkové vzorkování jako v předchozí diagnostice.
    # Součty mají význam integrálu z toků na konci 10ms intervalu.
    for a, b in ((90, 107), (107, 120), (120, 140)):
        total = [.01*math.fsum(col) for col in zip(*rows[a+1:b+1])]
        row = [y, variant, a/100, b/100]
        for k, last in ((3, 7), (9, 13), (14, 17)):
            q = total[k]
            row += [q, total[last]] + [v/q if q else None for v in total[k+1:last]]
        result.append(row)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='Pracovní složka porovnání hybnosti')
    parser.add_argument('output', type=Path, help='Souhrn průtoku do CSV')
    parser.add_argument('--exe', type=Path, help='Spustit osm doplňkových zkoušek')
    parser.add_argument('--jobs', type=int, default=1, help='Souběžné výpočty')
    args = parser.parse_args()
    cases = [(y, v, b) for y in (22, 24, 26, 28)
             for v, b in [('kontakt', 'contact'), ('hybnost', 'stream')]]
    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(lambda spec: evaluate(args.directory, args.exe, spec), cases))
    header = ['nY', 'varianta', 'od_s', 'do_s']
    for label in ('hrana', 'nad_P7'):
        header += [label+'_'+s for s in ('m3', 'ostatni_m3', 'z_m', 'u_m_s', 'w_m_s')]
    header += ['sestup_m3', 'sestup_ostatni_m3', 'sestup_x_m', 'sestup_w_m_s']
    args.output.parent.mkdir(exist_ok=True, parents=True)
    save(args.output, header, [r for result in results for r in result])


if __name__ == '__main__':
    main()
