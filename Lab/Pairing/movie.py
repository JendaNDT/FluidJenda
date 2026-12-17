"""Full HD comparison of the two branches for the four release states."""
from pathlib import Path
import shutil
import tempfile
import subprocess
from playwright.sync_api import sync_playwright

summary = """()=>{
 const ref=2.025*9.81,errors=[0,0],max=24;
 let cards='';
 for(const radius of [48,38]){
  choose(radius,'down',1,4,1);
  const a=values('down'),b=values('up');
  const spread=a.map((v,j)=>Math.abs(v-b[j]));
  const bar=(v,j)=>'<div class="result"><span>'+names[j]+'</span><div class="track">'+
    '<div class="marker" style="left:'+ref*100/max+'%"></div>'+
    '<div class="fill" style="background:var(--'+options[j]+');width:'+v*100/max+'%"></div></div>'+
    '<strong>'+fmt(v)+' N</strong></div>';
  const group=(title,vals)=>'<h3>'+title+'</h3>'+vals.map(bar).join('');
  cards+='<article><h2>Odstup '+fmt(r/10,1)+' mm</h2>'+group('Příjezd shora',a)+group('Příjezd zdola',b)+
   '<div class="span">Rozdíl mezi příjezdy <strong>'+fmt(spread[0])+' → '+fmt(spread[1])+' N</strong></div></article>';
  for(const j of [0,1])errors[j]+=(Math.abs(a[j]-ref)+Math.abs(b[j]-ref))/4
 }
 const label=pairing?'Vliv doplnění hustoty u stěn bloku':'Vliv odpuzování dvojic částic';
 el('main').innerHTML=el('.id').outerHTML+
  '<h1>'+label+'</h1><p>Průměrná síla vody za 2,083 ms při běžné gravitaci. Bílá čára označuje klidový vztlak '+fmt(ref)+' N.</p>'+
  '<div class="pair">'+cards+'</div><h2>Průměrná absolutní odchylka od klidového vztlaku</h2>'+
  '<div class="errors"><span>Zapnuto &nbsp; '+fmt(errors[0])+' N</span><span>Vypnuto &nbsp; '+fmt(errors[1])+' N</span></div>'+
  '<p>'+(pairing?'Odpuzování dvojic zapnuto · ':'')+'Čtyři výchozí stavy · pevný blok · nulová počáteční rychlost vody · výpočet na CPU mimo Unreal Engine</p>'
}"""
style = """
.film .pair{margin:46px 0 42px;gap:40px}
.film .pair article{padding:32px 48px}
.film .pair h2,.film main>h2{font-size:33px;color:var(--fg)}
.film main>h1{font-size:49px;margin:18px 0 10px}
.film main>p{font-size:25px}
.film h3{margin:30px 0 6px;font-size:25px}
.film .result,.film .span{display:flex;align-items:center;justify-content:space-between;font-size:24px;padding:8px 0;gap:26px}
.result span{width:103px}.result strong{min-width:126px;text-align:right}
.film .track{height:16px}
.film .marker{height:34px;top:-9px;width:3px}
.film .span{border-top:1px solid #33586a;margin-top:27px;padding-top:20px}
.errors{display:flex;gap:75px;font-weight:bold;font-size:32px;margin:18px 0 33px;color:var(--on)}
.errors span+span{color:var(--off)}
"""


def pairing_scenes(page,shot):
    for radius in (48,38):
        for direction in ('down','up'):
            for stage in range(5):
                message = ('Obě kopie začínají ve stejném stavu. Vpravo vypínáme odpuzování dvojic.' if stage==0 else
                           'Vidíme průběžný součet uvnitř jediného kroku. Korekce hustoty zůstává zapnutá.' if stage<4 else
                           'Porovnej obě síly s bílou čárou klidového vztlaku vlevo dole.')
                shot([radius,direction,1,stage,1],(1,1,1,1,3)[stage],message)
        shot([radius,'up',0,4,0],3,'Kontrolní pokus bez gravitace vody. Vypínáme ji jen na poslední krok.')


def capture(page,folder,build,name,scenes):
    page.set_content((build/f'{name}.html').read_text(encoding='utf-8'))
    page.evaluate("document.body.classList.add('film')")
    durations = []
    def shot(args,seconds,caption):
        page.evaluate("([args,msg])=>{choose(...args);el('#caption').textContent=msg}",[args,caption])
        assert page.evaluate('el("#caption").getBoundingClientRect().bottom<=1060')
        page.screenshot(path=folder/f'{len(durations)}.png')
        durations.append(seconds)
    scenes(page,shot)
    page.add_style_tag(content=style)
    page.evaluate(summary)
    assert page.evaluate('el("main>p:last-child").getBoundingClientRect().bottom<=1060')
    page.screenshot(path=build/f'{name}.jpg',quality=96)
    page.screenshot(path=folder/f'{len(durations)}.png')
    return durations+[8]


def render_movie(build,name,scenes):
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        with sync_playwright() as pw:
            browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
            page = browser.new_page(viewport=dict(width=1920,height=1080),offline=True)
            durations = capture(page,folder,build,name,scenes)
            browser.close()
        with (folder/'shots.txt').open('w',encoding='ascii') as f:
            for n,seconds in enumerate(durations):
                f.write(f"file '{n}.png'\nduration {seconds}\n")
            f.write(f"file '{len(durations)-1}.png'\n")
        subprocess.run(['ffmpeg','-v','error','-y','-f','concat','-i','shots.txt',
                        '-vf','fps=30,format=yuv420p','-t',str(sum(durations)),
                        '-c:v','libx264','-threads','2','-preset','veryfast','-crf','16',
                        '-movflags','+faststart',build/f'{name}.mp4'],cwd=folder,check=True)


if __name__=='__main__':
    from series import build
    render_movie(build,'Dvojice',pairing_scenes)
