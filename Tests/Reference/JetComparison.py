"""Kontrola řezů výstřikem a polohy zatížení nad kvádrem MARIN."""
import argparse
import csv
import json
import math
from pathlib import Path
import zipfile

from SurfaceChecks import experiment, grid_density, integral, series

COLUMNS = ('time_s,topX_m,topZ_m,up_m2_s,upU_m_s,upW_m_s,lowerZ_m,lowerU_m_s,lowerW_m_s,'
           'down_m2_s,downX_m,I5_Pa_s,wet5,I6_Pa_s,wet6,I7_Pa_s,wet7,I8_Pa_s,wet8')
NAMES = ('P5', 'P6', 'P7', 'P8')


def observed(path):
    import xlrd
    # Stejná identita archivu a stejné časování jako u D05.
    data = experiment(path)
    with zipfile.ZipFile(path) as archive:
        sheet = xlrd.open_workbook(file_contents=archive.read('test_case_2_exp_data.xls')).sheet_by_name('Experimental_data')
    indices = [sheet.row_values(0).index(x+' (Pa)') for x in NAMES]
    samples = [[r[0]] + [sheet.cell_value(i, k) for k in indices] for i, r in enumerate(data, 1)]
    if any(s[3] != r[4] for s, r in zip(samples, data)):
        raise ValueError('Neshoda P7 v měření')
    return samples


def extract(path):
    """Převod řádků rez z chybového výstupu SurfaceLab na přenositelný CSV."""
    fields = path.read_text(encoding='utf-8-sig').splitlines()
    return COLUMNS+'\n'+''.join(line[4:]+'\n' for line in fields if line.startswith('rez,'))


def check(trace, run):
    data = series(run, 2)
    nx, _, _ = grid_density(run)
    with trace.open(encoding='utf-8-sig') as source:
        if source.readline().strip() != COLUMNS:
            raise ValueError(f'Chybné sloupce v {trace}')
        rows = [list(map(float, r)) for r in csv.reader(source)]
    if len(rows) != len(data):
        raise ValueError(f'Neúplný řez v {trace}')
    for r, sample in zip(rows, data):
        if (len(r) != 19 or not all(map(math.isfinite, r)) or r[0] != sample[0] or
                not math.isclose(r[15], sample[9], rel_tol=1e-10, abs_tol=1e-11) or
                not math.isclose(r[16], sample[15], abs_tol=1e-10) or
                not all(0 <= r[k] <= 1+1e-10 for k in (12, 14, 16, 18)) or
                not 0 <= r[6] <= r[2] <= (nx+nx//4)/nx or min(r[3], r[5], r[9]) < 0 or
                (not .5 <= r[1] <= .95 if r[2] else r[1] != 0) or
                (not .5-1e-10 <= r[10] <= .83+1e-10 if r[9] else r[10] != 0)):
            raise ValueError(f'Nesouhlasí poloha, čas nebo odečet čidla v {trace} v řádku {r}')
    return rows


def fmt(value, digits=2):
    return '–' if value is None else f'{value:.{digits}f}'.replace('.', ',')


def compare(archive, directory, html=None):
    raw = observed(archive)
    ref = [integral(raw, k, .9, 1.4) for k in range(1, 5)]
    target = [100*integral(raw, 3, (i-1)/100, i/100) for i in range(91, 141)]
    cutoff = .1*max(target)
    curves = {}
    print('# v68 · Pohyb výstřiku a zatížení horní stěny\n')
    print('[Výklad a omezení](../Vystrik-v68.md) · [Průběh řezu](let.html)\n')
    print('Krok 1 ms. Výška z od dna v metrech. Vrchol je maximum v řezu do 1,4 s. '
          'Rychlosti u a w při stoupání v 0,56 s jsou v m/s. Spodní okraj je nad sloupcem P7 v 1,10 s. '
          'Poloha sestupu x je vážená průtokem od 0,9 do 1,2 s. Menší x míří za překážku. '
          'Nástup je konec prvního intervalu 10 ms s průměrným tlakem P7 alespoň '
          f'{fmt(cutoff,1)} Pa v okně nárazu. Poslední čtyři sloupce jsou impulsy v Pa·s od 0,9 do 1,4 s. '
          'Pomlčka označuje chybějící údaj.\n')
    print('| Y | Varianta | Vrchol | u | w | Spodní okraj | x sestupu | Nástup P7 [s] | P5 | P6 | P7 | P8 |')
    print('|---:|:---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|')
    onset = next(i/100 for i, p in enumerate(target, 91) if p >= cutoff)
    print('| – | Měření | – | – | – | – | – |', fmt(onset), '|', ' | '.join(map(fmt, ref)), '|')
    for n in (20, 24, 30, 36, 40):
        name = f'marin-{n}-1000.csv'
        sub = 'mezisite' if n == 24 else ''
        base = directory/sub
        curves[n] = {}
        for folder, title in [('drive', 'Původní'), ('odpor', 'Odpor'), ('rezy', 'Odpor a let')]:
            path = base/folder/name
            if folder == 'drive':
                run = directory.parent/'v68-prurezy'/sub/name
            elif folder == 'odpor':
                run = base/'odpor'/'vystup'/name
            else:
                run = base/name
            rows = check(path, run)
            curves[n][title] = [[round(x, 6) for x in r[:11]+[100*r[15]]] for r in rows[:141]]
            window = rows[91:141]
            impulses = [math.fsum(r[k] for r in window) for k in (11, 13, 15, 17)]
            down = sum(r[9] for r in window[:30])
            x = sum(r[9]*r[10] for r in window[:30])/down if down else None
            start = next((r[0] for r in window if 100*r[15] >= cutoff), None)
            v = (max(r[2] for r in rows[:141]), rows[56][4] if rows[56][3] else None,
                 rows[56][5] if rows[56][3] else None, rows[110][6] or None, x, start, *impulses)
            print(f'| {n} | [{title}]({path.relative_to(directory).as_posix()}) |', ' | '.join(map(fmt, v)), '|')
    if html:
        page = PAGE.replace('DATA_JSON', json.dumps([curves, target], ensure_ascii=False))
        html.write_text(page, encoding='utf-8', newline='\n')

PAGE = """<!doctype html>
<html lang="cs"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Výstřik nad překážkou · FluidJenda v68</title>
<style>
*{box-sizing:border-box}body{background:#101b28;color:#e4edf5;font:16px/1.5 system-ui;margin:1.6em auto;padding:0 1em;max-width:1070px}
header,nav,#legend{display:flex;align-items:center;gap:12px;flex-wrap:wrap}
h1{font-size:clamp(20px,4vw,30px);margin:0 auto 0 0}
p,small{color:#b6cadd}select,button{padding:.35rem .65rem;background:#1a3043;color:inherit;font:inherit;border:1px solid #587086;border-radius:6px}
nav{margin:1em 0;position:sticky;top:0;background:#101b28;padding:.6em 0}output{min-width:5em;text-align:right;font-variant-numeric:tabular-nums}
input{flex:1;min-width:110px;accent-color:#74efc3}svg{display:block;width:100%;margin:.65em 0;background:#152536;border-radius:8px}text{fill:#bfd2e1;font:14px system-ui}
table{width:100%;font-size:.92em;text-align:right;font-variant-numeric:tabular-nums}th,td{padding:5px;border-bottom:1px solid #304658}th:first-child{text-align:left}
</style>
<header><h1>Výstřik nad překážkou</h1><label>Dělení Y <select id="grid" aria-label="Počet buněk na metr napříč"></select> buněk/m</label></header>
<p>MARIN · krok 1 ms · záznam po 10 ms. Vrchol je výška nejvyšší vrstvy v řezu s alespoň 10 % vody. Křivka spojuje polohy v různých časech, které mohou patřit různým kapkám.</p>
<div id="legend"></div>
<nav><button id="back" aria-label="Předchozí čas">−</button><input id="time" type="range" min="0" max="140" value="110" aria-label="Čas"><button id="next" aria-label="Další čas">+</button><output id="clock"></output></nav>
<div id="plots"></div>
<div style="overflow:auto"><table><thead><tr><th>Výpočet</th><th>Vrchol [m]</th><th>u ↑ [m/s]</th><th>w ↑ [m/s]</th><th>Spodní okraj [m]</th><th>x ↓ [m]</th><th>P7 [Pa]</th></tr></thead><tbody id="metrics"></tbody></table></div>
<p>Šipkou ↑ je označen stoupající proud. Složka u míří podél kanálu a w vzhůru. Spodní okraj je nad čidlem P7. Poloha x ↓ je průměr sestupného proudu v řezu vážený průtokem. Rozsah 0,67 až 0,83 m odpovídá překážce. Menší x leží za ní. Průchod řezem ještě neznamená dotyk s povrchem.</p>
<small>Měření tlaku je k dispozici v okně nárazu 0,90 až 1,40 s. Každý bod představuje průměr za předchozích 10 ms. Výšku a rychlost zde nelze nezávisle ověřit čidlem P7.</small>
<script>
const [series,target]=DATA_JSON;
const $=id=>document.getElementById(id),grid=$('grid'),time=$('time');
const colors=['#92a8c4','#f4bd63','#68e6be','#ff8898'],fmt=(v,k=2)=>v===null?'–':v.toFixed(k).replace('.',',');
grid.innerHTML=Object.keys(series).map(n=>'<option>'+n+'</option>').join('');
grid.value='30';
$('legend').innerHTML=[...Object.keys(series[30]),'Měření P7'].map((s,i)=>'<b style="color:'+colors[i]+'">━ '+s+'</b>').join('');
function render(){
 const at=+time.value, runs=Object.entries(series[grid.value]);
 $('clock').textContent=fmt(at/100)+' s';
 function plot(label,lines,a,b,shade=false){
  const x=i=>65+i*6.4,y=v=>162-125*(v-a)/(b-a);
  let s='<svg viewBox="0 0 985 190" role="img" aria-label="'+label+'"><text x="65" y="21">'+label+'</text>';
  if(shade) s+='<rect x="65" width="896" y="'+y(.83)+'" height="'+(y(.67)-y(.83))+'" fill="#284459"/>';
  for(const v of [a,(a+b)*.5,b]) s+='<path stroke="#30495d" d="M65 '+y(v)+'h896"/><text x="55" y="'+(y(v)+4)+'" text-anchor="end">'+fmt(v,b>10?0:2)+'</text>';
  for(let i=0;i<=140;i+=20)s+='<text x="'+x(i)+'" y="182" text-anchor="middle">'+fmt(i/100,1)+' s</text>';
  s+='<path d="M'+x(at)+' 30V162" stroke="#fff" opacity=".6"/>';
  lines.forEach((v,j)=>{
   let d='',pen='M';
   v.forEach((q,i)=>{if(q===null){pen='M';return}d+=pen+x(i)+' '+y(q);pen='L'});
   s+='<path d="'+d+'" stroke="'+colors[j]+'" stroke-width="2.2" fill="none"/>';
   if(v[at]!==null)s+='<circle r="4" cx="'+x(at)+'" cy="'+y(v[at])+'" fill="'+colors[j]+'"/>';
  });
  return s+'</svg>';
 }
 const pressure=runs.map(([,r])=>r.map((v,i)=>i>90?v[11]:null));
 pressure.push([...Array(91).fill(null),...target]);
 const bound=f=>100*Math.round(f(...pressure.flat())/100);
 $('plots').innerHTML=plot('Výška vrcholu nad dnem [m]',runs.map(([,r])=>r.map(v=>v[2]||null)),0,1.3)+
  plot('Poloha sestupu x [m] · pás vyznačuje překážku',runs.map(([,r])=>r.map(v=>v[9]>1e-5?v[10]:null)),.48,.88,true)+
  plot('Tlak P7 [Pa] · průměr za 10 ms',pressure,bound(Math.min)-100,bound(Math.max)+100);
 $('metrics').innerHTML=runs.map(([title,r],j)=>{
  const v=r[at];
  return '<tr><th style="color:'+colors[j]+'">'+title+'</th>'+[v[2]||null,v[3]>1e-5?v[4]:null,v[3]>1e-5?v[5]:null,v[6]||null,v[9]>1e-5?v[10]:null,at>90?v[11]:null].map(q=>'<td>'+fmt(q)+'</td>').join('')+'</tr>';
 }).join('');
}
grid.onchange=time.oninput=render;
$('next').onclick=()=>{time.stepUp();render()};
$('back').onclick=()=>{time.stepDown();render()};
render();
</script></html>
"""


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path, help='Archiv měření SPHERIC 2')
    parser.add_argument('directory', type=Path, help='Adresář se sériemi a řezy')
    parser.add_argument('--html', type=Path, help='Zapsat interaktivní průběh')
    args = parser.parse_args()
    compare(args.archive, args.directory, args.html)
