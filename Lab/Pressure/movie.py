"""Render three experiments from the recorded data in a portrait video."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([part,i])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 const keys=['half-10-45-0','drain-half-10','fill-half-10-540'];
 const record=data[keys[part]],v=record.values[i];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 0',18,28,12,mint);
 text(['01   /   Vztlak','02   /   Mezera','03   /   Plnění'][part],414,28,13,grey,true);
 text(['Jak silně voda tlačí?','Kolik vody zbývá pod dnem?','Potopí se při plnění?'][part],18,75,part===1?25:29);
 text(['Porovnání s Archimédovým zákonem','Mezeru zmenšujeme z 60 na 10 mm','Dávka 540 ml při průtoku 180 ml/s'][part],18,105,16,grey);
 text(fmt(v.time_s,2)+' s',18,141,16,gold);
 text(part===2?'Zpomaleno 2×':'Zpomaleno 4×',414,141,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,154,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,154,396*i/(record.values.length-1),3);
 draw(record,i);
 ctx.save();ctx.beginPath();ctx.roundRect(16,177,400,368,16);ctx.clip();
 ctx.drawImage(scene,16,177,400,368);ctx.restore();
 text(['Síla v tomto snímku','Zpod dna ubylo','Z nádrže přiteklo'][part],18,584,16,grey);
 text(part===0?force(v.force_N):part===1?ml(1350-v.below_ml):ml(v.from_bath_ml),414,584,23,mint,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,609,396,1);
 text(['Co znamenají procenta?','Cílem je jedna vrstva částic.','Hranice nosnosti je 425 ml.'][part],18,649,21);
 text(['Měníme příspěvek vnější stěny k hustotě.','Zeleně vidíš vodu přímo pod nádobou.','I s vyšší dávkou nádoba zůstává na hladině.'][part],18,684,15,grey);
 text(['Při 50 % vyšla síla nejblíž klidové hodnotě.','Objem odhadujeme podle středů částic.','Částicový model zatím nadhodnocuje vztlak.'][part],18,709,15,grey);
 text('Výpočet mimo Unreal Engine',18,747,13,grey);text('Rozteč 10 mm',414,747,13,grey,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Tlak.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Tlak.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for part, count in enumerate([31, 46, 136]):
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [part, i]))
                if i == count-1:
                    (build/('Tlak.png' if part == 0 else f'scene{part}.png')).write_bytes(png)
                repeats = (2 if part == 2 else 4) if i < count-1 else 72
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()
