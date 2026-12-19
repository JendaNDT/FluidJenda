"""Make a local, offline comparison of the MARIN gauges and SurfaceLab outputs."""
import argparse
import json
from pathlib import Path
from statistics import mean

from SurfaceChecks import IMPACT, experiment, integral, rms, series, wall_interval


def comparison(archive, paths):
    raw=experiment(archive)
    ref=[r for r in raw if 0<=r[0]<=2]
    groups=[[] for _ in range(201)]
    for row in ref:
        groups[round(row[0]*100)].append(row)
    observed=[[round(mean(r[k] for r in group),6) for group in groups] for k in (1,2)]
    for k in (3,4):
        observed.append([0]+[round(100*integral(raw,k,(i-1)/100,i/100),3) for i in range(1,201)])
    for k in (3,4):
        observed.append([0]+[round(max(r[k] for r in ref if (i-1)/100<r[0]<=i/100),2) for i in range(1,201)])
    for k,(lo,hi) in enumerate(IMPACT.values(),3):
        observed.append([0 if i/100<=lo else round(integral(raw,k,lo,min(i/100,hi)),4) for i in range(201)])
    data=[observed]
    metrics=[]
    labels = []
    for path in paths:
        _, n, hz = path.stem.split('-')
        labels.append(f'{100/int(n):.3g} cm · {hz} Hz'.replace('.', ','))
        sim = series(path, 2)
        if len(sim)!=201 or len(sim[0]) not in (18,24) or any(len(r)!=len(sim[0]) for r in sim):
            raise ValueError(f'Expected 100 Hz wall diagnostics in {path}')
        data.append([[round(r[k],6) for r in sim] for k in (1,2)] +
                    [[round(100*r[k],3) for r in sim] for k in (8,9)] +
                    [[round(r[k],2) for r in sim] for k in (10,11)])
        stats=[1000*rms(sim,ref,k) for k in (1,2)]
        for k,(lo,hi) in enumerate(IMPACT.values(),3):
            target=integral(raw,k,lo,hi)
            predicted=wall_interval(sim,k,lo,hi)[0]
            data[-1].append([0 if i/100<=lo else round(wall_interval(sim,k,lo,min(i/100,hi))[0],4)
                             for i in range(201)])
            result=[target,predicted,100*abs(predicted/target-1)]
            if len(sim[0])==24:
                gas,film=(sum(r[k+j] for r in sim if lo<r[0]<=hi) for j in (15,17))
                result.extend([predicted-film-gas,film,gas])
            stats.append(result)
        metrics.append(stats)
    data.append(metrics)
    return PAGE.replace('@DATA@', json.dumps(data, separators=(',', ':'))).replace(
        '@OPTIONS@', ''.join(f'<option value="{i}">{name}</option>' for i,name in enumerate(labels, 1)))


PAGE = """<!doctype html>
<html lang="cs">
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>FluidJenda v68 · MARIN</title>
<style>
*{box-sizing:border-box}
body{margin:0 auto;padding:26px 4%;max-width:1280px;color:#102e41;background:#f4f6f7;font:15px/1.5 system-ui,sans-serif}
header,section,.head{display:flex;align-items:center;justify-content:space-between;gap:12px;flex-wrap:wrap}
h1,h2,p{margin:0}h1{font-size:clamp(23px,3vw,34px);letter-spacing:-.03em}h2{font-size:17px}
small{font-size:12px;color:#536879;font-weight:650;letter-spacing:.13em}
select{margin-left:8px;padding:8px;border:1px solid #becdd3;border-radius:6px;background:white;color:inherit;font:inherit}
section{margin:16px 0}.key{display:flex;gap:18px;font-weight:650}
b{color:#006d77}em{color:#bb4709;font-style:normal;font-weight:650}
input{flex:1;min-width:120px;accent-color:#1f4356}output{font-weight:bold;min-width:58px}
main{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:14px}
article{background:white;border:1px solid #d5e0e4;padding:14px 18px 4px;border-radius:10px}
svg{display:block;width:100%;touch-action:pan-y;cursor:crosshair}
text{font-size:13px;fill:#536879}
strong,output{font-variant-numeric:tabular-nums}
footer{font-size:13px;color:#425b6a;margin-top:12px}a{color:#006d77}
.result{font-size:13px;border-top:1px solid #e1e9ec;padding:7px 0;color:#425b6a;font-variant-numeric:tabular-nums}
.status{color:#006d57;font-weight:650}.fail{color:#aa3513}
@media(max-width:800px){main{grid-template-columns:1fr}.key{width:100%}article{padding:9px}}
</style>
<header><div><small>FLUIDJENDA &nbsp; / &nbsp; v68 &nbsp; / &nbsp; D05</small>
<h1>Průlom vody v nádrži MARIN</h1></div>
<label>Výpočet<select id="resolution">@OPTIONS@</select></label></header>
<section><div class="key"><b>● Měření</b><em>● Simulace</em></div>
<label>Tlak<select id="type"><option value="0">Průměr za 10 ms</option><option value="2">Maximum za 10 ms</option><option value="4" selected>Impuls v okně nárazu</option></select></label>
<label for="time">Čas</label><input id="time" type="range" min="0" max="200" value="140">
<output id="clock" for="time"></output></section>
<main></main>
<footer><p>Šedé pásy vyznačují intervaly nárazu pro výpočet impulsu. Přerušovaný rámeček ukazuje původní okno P7 před dopadem.</p>
<p>Čas udává konec 10ms intervalu. Impuls se sčítá pouze v šedém pásu. Limit 15 % platí pro výsledný impuls. Výšky se hodnotí po celé dvě sekundy bez časového posunu.
Zdroj měření <a href="https://www.spheric-sph.org/tests/test-02">SPHERIC 2</a>.</p></footer>
<script>
const data=@DATA@, pick=document.querySelector('select'), slider=document.querySelector('input');
const fmt=(x,n=1)=>x.toFixed(n).replace('.',',');
const specs=[['H2 · před překážkou','cm',100,40],['H4 · zásobník','cm',100,60],
 ['P1 · čelo překážky','kPa',.001,14],['P7 · horní plocha','kPa',.001,4]];
const type=document.getElementById('type'), metrics=data.pop();
const column=k=>k<2?k:k+Number(type.value);
const units=k=>k>1 && type.value==='4'?['Pa·s',1,k===2?1800:110]:specs[k].slice(1);
pick.selectedIndex=Math.max(0,pick.options.length-2);
function plot(){
 const sim=data[+pick.value];
 const stats=metrics[+pick.value-1];
 const panels=specs.map(([name],k)=>{
 const [,scale,high]=units(k);
 const col=column(k);
 const max=Math.max(high,Math.ceil(Math.max(...sim[col],...data[0][col])*scale/2)*2);
 const min=Math.min(0,...sim[col],...data[0][col])*scale;
 const low=min<-.02*max?Math.floor(min):0;
 const y=v=>183-162*(v-low)/(max-low);
 let s='';
 if(k>1) s+='<rect x="'+(k==2?117:255)+'" y="21" width="'+(k==2?80.5:115)+'" height="162" fill="#e9eef0"/>';
 if(k==3) s+='<rect x="140" y="21" width="115" height="162" fill="none" stroke="#718992" stroke-dasharray="4 3"/>';
 for(let i=0;i<5;i++){
 const h=low+i*(max-low)/4,x=48+115*i;
 s+='<path d="M48 '+y(h)+'h460" stroke="#d7e2e7"/><text x="39" y="'+(y(h)+4)+'" text-anchor="end">'+fmt(h,h%1?1:0)+'</text>';
 s+='<text x="'+x+'" y="210" text-anchor="middle">'+fmt(i/2)+'</text>';
 }
 for(const [values,color] of [[data[0][col],'#006d77'],[sim[col],'#d45712']]){
 const points=values.map((v,i)=>[48+2.3*i,y(v*scale).toFixed(2)].join(',')).join(' ');
 s+='<polyline stroke-linejoin="round" fill="none" stroke="'+color+'" stroke-width="2.4" points="'+points+'"/>';
 }
 const el=document.createElement('article');
 el.innerHTML='<div class="head"><h2>'+name+'</h2><strong></strong></div><svg viewBox="0 0 530 222">'+s+'<path class="marker" stroke="#273d4c" stroke-dasharray="3 3" d="M0 16v174"/></svg>';
 const m=stats[k],fail=k<2?m>30:m[2]>15;
 const detail=k<2?'RMS '+fmt(m,2)+' mm · mez 30 mm':
   'Impuls <b>'+fmt(m[0])+'</b> · <em>'+fmt(m[1])+'</em> Pa·s · chyba '+fmt(m[2],2)+' %';
 el.insertAdjacentHTML('beforeend','<div class="result">'+detail+' · <span class="status'+(fail?' fail':'')+'">'+(fail?'Mimo mez':'V mezích')+'</span></div>');
 if(k>1 && m.length===6) el.insertAdjacentHTML('beforeend','<div class="result">Přímý kontakt '+fmt(m[3])+' · film '+fmt(m[4])+' · kapsa '+fmt(m[5])+' Pa·s</div>');
 el.querySelector('svg').onpointermove=e=>{
 const b=e.currentTarget.getBoundingClientRect();
 slider.value=Math.round(((e.clientX-b.left)*530/b.width-48)/2.3); read();
 };
 return el;
 });
 document.querySelector('main').replaceChildren(...panels);
 read();
}
function read(){
 const i=+slider.value;
 document.querySelector('output').textContent=fmt(i/100,2)+' s';
 document.querySelectorAll('article').forEach((el,k)=>{
 const [unit,scale]=units(k),prec=k<2 || scale===1?1:2;
 el.querySelector('strong').innerHTML='<b>'+fmt(data[0][column(k)][i]*scale,prec)+'</b> · <em>'+fmt(data[+pick.value][column(k)][i]*scale,prec)+'</em> '+unit;
 el.querySelector('.marker').setAttribute('transform','translate('+(48+2.3*i)+' 0)');
 });
}
slider.oninput=read; pick.onchange=type.onchange=plot; plot();
</script></html>
"""

if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('archive', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('runs', type=Path, nargs='+')
    args=parser.parse_args()
    args.output.write_text(comparison(args.archive, args.runs), encoding='utf-8')
