"""v68, ověření stopy výstřiku ve všech 28 případech MARIN."""
import argparse
import concurrent.futures
import csv
from itertools import accumulate
import json
import math
from pathlib import Path
import subprocess
import sys
import tempfile

from JetComparison import check, extract, observed
from SurfaceChecks import IMPACT, WINDOWS, experiment, grid_density, integral, rms, series, wall_interval

BASE = Path(__file__).resolve().parents[2]/'docs/protokoly/v68-vystrik'
GRIDS = {
    'main': [(20, 500)] + [(n, hz) for n in (20, 30, 32, 36, 40) for hz in (1000, 2000)
                           if n != 32 or hz != 2000],
    'mid': [(n, hz) for n in (22, 24, 26, 28) for hz in (500, 1000, 2000)],
    'cube': [(n, 1000) for n in range(20, 31, 2)]
}
GROUPS = {'main': 'hlavní', 'mid': 'mezisítě', 'cube': 'krychle'}
FOLDERS = {'main': '', 'mid': 'mezisite', 'cube': 'krychle'}
VARIANTS = {'původní': None, 'stopa': '', 'objem': 'exact', 'dopad': 'plate', 'kapky': 'isolated'}


def cases(root):
    for group, grids in GRIDS.items():
        for n, hz in grids:
            name = f'marin-{n}-{hz}.csv'
            for variant, folder in VARIANTS.items():
                path = BASE/FOLDERS[group]/name if folder is None else root/folder/group/name
                yield group, n, hz, variant, path


def switches(variant):
    """Závislosti společné pro spuštění i kontrolu uloženého běhu."""
    rim = variant == 'koruna'
    corners = variant == 'rohy' or rim
    if corners:
        variant = 'hybnost'
    return {
        '--reservoir': variant in ('objem', 'dopad', 'kapky', 'hrana', 'kontakt', 'hybnost'),
        '--capture': variant in ('dopad', 'kapky', 'hrana', 'kontakt', 'hybnost'),
        '--isolated': variant in ('kapky', 'hrana', 'kontakt', 'hybnost'),
        '--edge': variant == 'hrana',
        '--contact': variant in ('kontakt', 'hybnost'),
        '--momentum': variant == 'hybnost',
        '--corners': corners,
        '--rim': rim,
    }


def run(exe, case, mode='marin'):
    group, n, hz, variant, path = case
    flags = ['--spray', '--cut', '--deposit', '--plume', '--flight', '--track', '--compact']
    flags.extend(flag for flag, enabled in switches(variant).items() if enabled)
    if variant in ('rohy', 'koruna') and mode == 'marin':
        flags.append('--sides')
    if group != 'cube':
        flags.append('--crest')
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('wb') as data, path.with_suffix('.log').open('wb') as log:
        subprocess.run([exe, mode, str(n), str(hz), '200', *flags], stdout=data, stderr=log, check=True)


def evaluate(case, ref, threshold):
    group, n, hz, variant, path = case
    nx = n if group == 'cube' else max(n, 32)
    if grid_density(path) != (nx, n, nx):
        raise ValueError(f'Chybné dělení sítě v {path}')
    data = series(path, 2)
    if variant == 'původní':
        trace = check(path.parent/'rezy'/path.name, path)
    else:
        log = path.with_suffix('.log')
        keys = set(log.read_text(encoding='utf-8-sig').split())
        flags = switches(variant)
        expected = {f'coarse_rim={int(.16*nx < 5)}'} if flags['--rim'] else set()
        if {s for s in keys if s.startswith('coarse_rim=')} != expected:
            raise ValueError(f'Chybná volba podle výšky překážky v {log}')
        if (any(k.startswith(('posun_m=', 'faze_y=')) for k in keys) or
                not {'spray=1', 'cut=1', 'solid_m3=0.01024', 'deposit=1', 'plume=1', 'flight=1',
                 'compact=1'} <= keys or
                ('reservoir_m3=0.671' in keys) != flags['--reservoir'] or
                any((flag[2:]+'=1' in keys) != enabled for flag, enabled in flags.items()
                    if flag != '--reservoir')):
            raise ValueError(f'Chybí příslušné volby v {log}')
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp)/path.name
            out.write_text(extract(log), encoding='utf-8')
            trace = check(out, path)
    if any(len(r) != 28 or r[27] < 0 or not 0 <= r[14] <= 1+1e-12
           or not 0 <= r[15] <= 1+1e-12 for r in data):
        raise ValueError(f'Chybné odečty tlaku v {path}')
    if data[0][27] or any(a[22] > b[22] or a[23] > b[23] for a, b in zip(data, data[1:])):
        raise ValueError(f'Nesouhlasí počáteční impuls nebo statistika vzduchu v {path}')
    for gap, trace_height, base in (r[24:27] for r in data):
        if not (gap >= -1 and gap.is_integer() and trace_height >= 0 and 0 <= base <= 1
                and (gap == 0) == (base >= .1) and (gap != 0 or trace_height == 0)):
            raise ValueError(f'Neplatná vzduchová mezera v {path}')
    vol = data[0][5]
    if switches(variant)['--reservoir'] and abs(vol-.671) > 1e-12:
        raise ValueError(f'Chybný objem v {path}')
    if variant in ('kontakt', 'hybnost', 'rohy', 'koruna') and any(r[21] != 0. for r in data):
        raise ValueError(f'Dvojí zatížení P7 přes vzduchovou mezeru v {path}')
    drift = max(abs(r[5]/vol-1) for r in data)
    h2, h4 = (rms(data, ref, k) for k in (1, 2))
    p1 = wall_interval(data, 3, *IMPACT['P1'])[0]
    early = wall_interval(data, 4, *WINDOWS['P7'])[0]
    first = wall_interval(data, 4, .9, 1.2)[0]
    p7 = wall_interval(data, 4, *IMPACT['P7'])[0]
    err = p7/integral(ref, 4, *IMPACT['P7'])-1
    window = trace[91:141]
    start = next((r[0] for r in window if r[15] >= threshold), None)
    down = math.fsum(r[9] for r in window[:30])
    x = math.fsum(r[9]*r[10] for r in window[:30])/down if down else None
    p5, p6, p8 = (math.fsum(r[k] for r in window) for k in (11, 13, 17))
    drops = math.fsum(r[27] for r in data[91:141])
    basic = (max(h2, h4) <= .03 and drift <= 1e-6 and
             abs(p1/integral(ref, 3, *IMPACT['P1'])-1) <= .15)
    return [GROUPS[group], nx, n, hz, variant, vol, drift, h2, h4, p1, early, first, p7-first,
            p5, p6, p7, p8, drops, x, start, 100*err, int(abs(err) <= .15),
            int(basic and abs(err) <= .15), int(basic and abs(early/integral(ref, 4, *WINDOWS['P7'])-1) <= .15)]


PAGE = """<!doctype html>
<html lang="cs"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Stopa dopadu · FluidJenda v68</title>
<style>
*{box-sizing:border-box}body{max-width:970px;margin:3vw auto;padding:0 16px;font:16px/1.5 system-ui;color:#162f3c;background:#f6fafb}
h1{font-size:clamp(23px,4vw,36px);margin:0}p{margin:.5rem 0 1rem}
select,button{padding:.5rem;color:inherit;background:white;font:inherit;border:1px solid #a3b8c2;border-radius:6px;max-width:100%}
button{cursor:pointer}nav{display:flex;align-items:center;gap:.45rem;flex-wrap:wrap}
svg{display:block;width:100%;margin:1rem 0;background:white}text{fill:#4a636e;font-size:15px}
table{width:100%;font-variant-numeric:tabular-nums;border-collapse:collapse;white-space:nowrap}th,td{text-align:right;padding:.45em;border-bottom:1px solid #d5e0e5}
th:first-child{text-align:left}#data{overflow:auto}b{color:#932f18}strong{color:#136541}small{color:#446171}
</style>
<h1>Jak se mění zatížení překážky</h1>
<p>Impuls P7 od 0,90 do 1,40 s v Pa·s. Zelený pás označuje přípustné rozmezí na konci okna. Svislá čára odděluje první část nárazu do 1,20 s.</p>
<nav><label for="grid">Síť X × Y × Z v buňkách na metr a nejdelší krok</label>
<button id="prev" aria-label="Předchozí síť">←</button><select id="grid"></select><button id="next" aria-label="Další síť">→</button></nav>
<svg viewBox="0 0 860 306" role="img" aria-label="Kumulovaný tlakový impuls P7 v čase"></svg>
<div id="data"></div>
<p><small>Impulsy v Pa·s. Chyba P7 je vztažená k měření, mez činí ±15 %. VARIANT_NOTE Sloupec Kapky je jejich přímý impuls na P7. U kraje kvádru se může poloha sondy posunout na nejbližší dostupnou stěnu.</small></p>
<script>
const [labels,obs,groups]=DATA_JSON;
const names=VARIANT_NAMES,colors=['#142633','#a04812','#8242b7','#007b71','#b72d68','#1255cf'];
const select=document.getElementById('grid'),fmt=v=>v.toLocaleString('cs-CZ',{minimumFractionDigits:2,maximumFractionDigits:2});
labels.forEach((s,i)=>select.add(new Option(s,i)));
function show(index){
  select.selectedIndex=(index+labels.length)%labels.length;
  const rows=[obs,...groups[select.selectedIndex]],target=obs[1][2],top=Math.ceil(Math.max(...rows.flatMap(r=>r[0]),target*1.15)/40)*40;
  const lo=Math.min(0,...rows.flatMap(r=>r[0])),x=i=>68+i*15.3,y=v=>263-236*(v-lo)/(top-lo);
  let svg='<rect x="68" width="765" y="'+y(target*1.15)+'" height="'+(y(target*.85)-y(target*1.15))+'" fill="#d4f1e2"/>';
  for(let n=0;n<=4;n++){
    const v=n*top/4;
    svg+='<path d="M68 '+y(v)+'h765" stroke="#d7e2e8"/><text x="58" y="'+(y(v)+5)+'" text-anchor="end">'+v+'</text>';
  }
  for(let i=0;i<=50;i+=10)svg+='<text x="'+x(i)+'" y="289" text-anchor="middle">'+fmt((90+i)/100)+' s</text>';
  svg+='<path d="M'+x(30)+' 23v240" stroke="#627482" stroke-dasharray="4 4"/>';
  let table='<table><thead><tr><th>Varianta</th><th>P5</th><th>P6</th><th>P7</th><th>P8</th><th>P7 do 1,20 s</th><th>Kapky</th><th>Chyba P7</th></tr></thead><tbody>';
  rows.forEach(([curve,values,drops],i)=>{
    const err=100*(values[2]/target-1),tag=Math.abs(err)<=15?'strong':'b';
    svg+='<polyline fill="none" stroke="'+colors[i]+'" stroke-width="'+(i===0?3.5:2.3)+'" points="'+curve.map((v,j)=>x(j)+','+y(v)).join(' ')+'"/>';
    table+='<tr><th style="color:'+colors[i]+'">'+names[i]+'</th>'+[...values,curve[30]].map(v=>'<td>'+fmt(v)+'</td>').join('')+'<td>'+(i?drops.toPrecision(3).replace('.',','):'–')+'</td><td>'+(i?'<'+tag+'>'+fmt(err)+' %</'+tag+'>':'–')+'</td></tr>';
  });
  document.querySelector('svg').innerHTML=svg;
  document.getElementById('data').innerHTML=table+'</tbody></table>';
}
select.onchange=()=>show(select.selectedIndex);
document.getElementById('prev').onclick=()=>show(select.selectedIndex-1);
document.getElementById('next').onclick=()=>show(select.selectedIndex+1);
show(0);
</script></html>
"""


def plot(path, archive, matrix, results, *, names=None, note=None):
    raw = observed(archive)
    labels, groups = [], []
    obs = [[round(integral(raw, 3, .9, i/100), 6) for i in range(90, 141)],
           [integral(raw, k, .9, 1.4) for k in range(1, 5)], None]
    for case, row in zip(matrix, results):
        if case[3] == matrix[0][3]:
            dt = str(1000/row[3]).replace('.', ',')
            labels.append(f'{row[0]} · {row[1]} × {row[2]} × {row[1]} · {dt} ms')
            groups.append([])
        curve = [round(v, 6) for v in accumulate((r[9] for r in series(case[-1], 2)[91:141]), initial=0)]
        groups[-1].append([curve, row[13:17], row[17]])
    names = names or ['Měření', 'Původní', '+ stopa', '+ objem', '+ dopad', '+ oddělení']
    note = note or ('Původní běh používá odpor a let. Každý další řádek přidává jednu úpravu. '
                    'Značka + objem znamená přesnou délku nádrže. Poslední varianta omezuje opravu rozptylu na řídké kapky.')
    if any(len(group)+1 != len(names) for group in groups):
        raise ValueError('Nesouhlasí popisky variant grafu')
    page = PAGE.replace('VARIANT_NAMES', json.dumps(names, ensure_ascii=False)).replace('VARIANT_NOTE', note)
    path.write_text(page.replace('DATA_JSON', json.dumps([labels, obs, groups], ensure_ascii=False)),
                    encoding='utf-8', newline='\n')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', type=Path, help='Pracovní složka mimo zdrojové soubory')
    parser.add_argument('archive', type=Path, help='Referenční měření spheric.zip')
    parser.add_argument('--exe', type=Path, help='Před porovnáním nově spustit SurfaceLab')
    parser.add_argument('--html', type=Path, help='Uložit přepínatelný graf P7 se všemi sítěmi')
    parser.add_argument('--jobs', type=int, default=1, help='Počet současných výpočtů')
    args = parser.parse_args()
    ref = [r for r in experiment(args.archive) if 0 <= r[0] <= 2]
    threshold = .1*max(integral(ref, 4, (i-1)/100, i/100) for i in range(91, 141))
    matrix = list(cases(args.directory))
    if args.exe:
        with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
            list(pool.map(lambda case: run(args.exe.resolve(), case),
                          [case for case in matrix if case[3] != 'původní']))
    results = [evaluate(case, ref, threshold) for case in matrix]
    if args.html:
        plot(args.html, args.archive, matrix, results)
    writer = csv.writer(sys.stdout, lineterminator='\n')
    writer.writerow(('rada,nXZ,nY,Hz,varianta,objem_m3,rel_zmena,H2_rms_m,H4_rms_m,P1_Pas,'
                     'P7_pred_Pas,P7_do_120_Pas,P7_od_120_Pas,P5_Pas,P6_Pas,P7_Pas,P8_Pas,'
                     'P7_kapky_Pas,x_sestup_m,nastup_s,chyba_P7_pct,P7_ok,naraz_ok,D05_ok').split(','))
    for row in results:
        writer.writerow([format(v, '.12g') if isinstance(v, float) else v for v in row])
    final = [r for r in results if r[4] == 'kapky']
    for group in GROUPS.values():
        sub = [r for r in final if r[0] == group]
        print(group, 'P7', sum(r[-3] for r in sub), '/', len(sub), 'náraz', sum(r[-2] for r in sub),
              'D05', sum(r[-1] for r in sub), file=sys.stderr)
    return 0 if all(r[-2] and r[-1] for r in final) else 1


if __name__ == '__main__':
    sys.exit(main())
