"""Render three experiments with the same slices as the phone player."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([part,i,n])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 if(i===0){
   spacing.value=part===2?'10':'15';
   choose(part)
 }
 const j=part===0?14-i:i;
 const a=topRows[j],b=bottomRows[j];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 3',18,26,12,mint);
 text(['01   /   Vrstvy','02   /   Čekání','03   /   Plnění'][part],414,26,13,grey,true);
 text(['Stejná výška, jiná síla','Co změní čas?','Potopí se sama?'][part],18,67,28);
 text(['Porovnání po zastavení v různých výškách.','Dno držíme stále ve výšce 42,5 mm.','Plnění bez postrčení až do 756 ml.'][part],18,94,15,grey);
 text(part===0?'Dno '+height(a.base_mm):axis(a)+' s'+(part===1?' navíc':''),18,125,16,gold);
 text(part===2?'Dodáno '+ml(a.delivered_ml):'Očekáváno '+force(a.reference_N),414,125,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,135,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,135,396*i/(n-1),3);
 draw(j);
 ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,450,16);ctx.clip();
 ctx.drawImage(scene,16,153,400,450);ctx.restore();
 text(part===2?'Rozdíl výšek':'Rozdíl sil',18,639,16,grey);
 text(part===2?height(Math.abs(a.base_mm-b.base_mm)):force(Math.abs(a.water_N-b.water_N)),414,639,22,mint,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,662,396,1);
 text(['Poloha dna je v obou případech stejná.','Rozdíl sil postupně klesá.','Žlutá čára značí pomocný doraz.'][part],18,697,17);
 text(['Síla je průměr za posledních 0,10 s zastávky.',
       'Za posledních 0,30 s činí průměrný rozdíl 1,19 N.',
       'Měníme odstup částic od povrchu nádoby.'][part],18,720,14,grey);
 text('Výpočet mimo Unreal Engine',18,749,13,grey);text('Rozteč '+d+' mm',414,749,13,grey,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Vrstvy.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Vrstvy.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for part, count in enumerate([14, 73, 244]):
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [part, i, count]))
                if i == count-1:
                    (build/('Vrstvy.png' if part == 0 else f'scene{part}.png')).write_bytes(png)
                repeats = [13, 2, 1][part] if i < count-1 else 60
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()
