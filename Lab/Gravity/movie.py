"""A 40 s Full HD walk-through of the measured phases and a final comparison."""
from pathlib import Path
import tempfile
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

summary = """()=>{
 const rows=[48,38].map(k=>{
  r=k;i=4;
  const pair=[1,0].map(g=>{
   const a=row(g,'down').net,b=row(g,'up').net;
   return [a,b,b-a]
  });
  return {r,pair}
 });
 const peak=Math.max(...rows.flatMap(t=>t.pair.flatMap(pair=>pair.slice(0,2))));
 const card=({r,pair})=>'<section><h2>Odstup '+fmt(r/10,1)+' mm</h2>'+pair.map(([a,b,delta],j)=>{
  const bar=(label,v)=>'<div class="line"><span>'+label+'</span><div class="track"><div style="width:'+100*v/peak+'%"></div></div><b>'+fmt(v)+'</b></div>';
  return '<div class="group" style="--tone:var(--'+(j?'amber':'green')+')"><h3>'+(j?'Bez gravitace':'S gravitací')+'</h3>'+
   bar('Shora',a)+bar('Zdola',b)+'<div class="line delta">Zdola − shora<b>'+sign(delta)+'</b></div></div>'
 }).join('')+'</section>';
 el('main').innerHTML='<div class="id">FLUIDJENDA &nbsp; / &nbsp; 46 &nbsp; &nbsp; VZTLAK</div>'+
 '<h1>Impuls vody na pevný blok</h1><p>Celý krok po čtyřech korekcích &nbsp; · &nbsp; 2,083 ms &nbsp; · &nbsp; hodnoty v mN·s</p>'+
 '<div class="results">'+rows.map(card).join('')+'</div>'+
 '<h2>Jak se projevil směr příjezdu?</h2><p id="verdict"></p>'+
 '<p class="endnote">Počáteční rychlosti vody jsou nulové. Gravitaci vypínáme jen na poslední krok. Výpočet na CPU mimo Unreal Engine.</p>';
 el('#verdict').textContent=rows.every(t=>t.pair.every(p=>p[2]<0))?
  'Po příjezdu zdola byl impuls vzhůru menší v obou pokusech, i když jsme na jeden krok vypnuli gravitaci.':
  'Porovnej rozdíl mezi příjezdy s gravitací a bez ní.';
}"""
style = """
.film .id{font-size:17px}
.film .results{display:grid;grid-template-columns:1fr 1fr;gap:40px;margin:42px 0}
.film .results section{background:var(--panel);border:1px solid var(--edge);border-radius:24px;padding:32px 48px}
.film .results h2,.film main>h2{font-size:33px}
.film .group{margin-top:30px}
.film .group h3{font-size:27px;color:var(--tone)}
.line{display:flex;justify-content:space-between;align-items:center;gap:30px;font-size:25px;padding:8px 0}
.line span{width:90px}
.line b{text-align:right;width:115px}
.track{flex:1;background:#18384a;height:17px;border-radius:4px;overflow:hidden}
.track div{height:100%;background:var(--tone)}
.delta{color:var(--tone);border-top:1px solid #33586a;margin-top:8px;padding-top:12px}
.film main>h1{font-size:52px;margin:14px 0 7px}
.film main>p{font-size:26px;margin-top:8px}
.film main>p.endnote{font-size:19px;margin-top:23px}
"""


def scenes():
    for radius in (48,38):
        for direction in ('down','up'):
            for stage in range(5):
                message = ('Vpravo je gravitace vody vypnutá jen pro tento krok.' if not stage else
                           'Kontakt měříme v každém políčku. Reakci při korekci hustoty přičítáme v tabulce.' if stage<4 else
                           'Výsledný impuls vody je rozdíl mezi spodní a horní stěnou. Tíhu bloku jsme neodečetli.')
                yield [radius,direction,stage,message],(2,1,1,1,3)[stage]


def capture(page,folder):
    page.set_content((build/'Gravitace.html').read_text(encoding='utf-8'))
    page.evaluate("document.body.classList.add('film');el('#narration').hidden=false")
    durations = []
    for args,duration in scenes():
        page.evaluate("([r,d,i,msg])=>{choose(r,d,i);el('#narration').textContent=msg}",args)
        assert page.evaluate('el("#narration").getBoundingClientRect().bottom<=1060')
        page.screenshot(path=folder/f'{len(durations)}.png')
        durations.append(duration)
    page.add_style_tag(content=style)
    page.evaluate(summary)
    assert page.evaluate('el(".endnote").getBoundingClientRect().bottom<=1060')
    page.screenshot(path=build/'Gravitace.jpg',quality=96)
    page.screenshot(path=folder/f'{len(durations)}.png')
    return durations+[8]


def main():
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        with sync_playwright() as pw:
            browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
            page = browser.new_page(viewport=dict(width=1920,height=1080),offline=True)
            durations = capture(page,folder)
            browser.close()
        # Keep the last image as an explicit end marker for the concat demuxer.
        with (folder/'shots.txt').open('w',encoding='ascii') as f:
            for n,seconds in enumerate(durations):
                f.write(f"file '{n}.png'\nduration {seconds}\n")
            f.write(f"file '{len(durations)-1}.png'\n")
        subprocess.run(['ffmpeg','-v','error','-y','-f','concat','-i','shots.txt',
                        '-vf','fps=30,format=yuv420p','-t',str(sum(durations)),
                        '-c:v','libx264','-threads','2','-preset','veryfast','-crf','16',
                        '-movflags','+faststart',build/'Gravitace.mp4'],cwd=folder,check=True)


if __name__=='__main__':
    main()
